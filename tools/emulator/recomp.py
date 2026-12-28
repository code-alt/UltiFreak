# SPDX-License-Identifier: MIT
"""Static recompiler: Thumb-2 + VFP code of a memory image -> C.

Every function that can be reached from the given entry points becomes one C function. A `bl`
becomes a C call and a return becomes a C return; indirect calls go through a lookup by address.
The guest memory sits at a fixed host address (MB), so a guest pointer p is simply MB + p."""
import re, struct
from capstone import *

CC = {"eq": "Z", "ne": "!Z", "hs": "C", "cs": "C", "lo": "!C", "cc": "!C", "mi": "N", "pl": "!N", "vs": "V", "vc": "!V",
      "hi": "(C&&!Z)", "ls": "(!C||Z)", "ge": "(N==V)", "lt": "(N!=V)", "gt": "(!Z&&N==V)", "le": "(Z||N!=V)"}
REG = {"sb": "r9", "sl": "r10", "fp": "r11", "ip": "r12", "sp": "r13", "lr": "r14", "pc": "r15"}
SPLIT = re.compile(r",\s*(?![^\[\]{}]*[\]}])")
DP = ("add", "sub", "rsb", "adc", "sbc", "and", "orr", "eor", "bic", "orn", "mov", "mvn", "lsl", "lsr", "asr", "ror", "mul", "rrx")


class Recompiler:
    def __init__(s, read, code):
        s.read, s.code = read, code            # read(addr, n) -> bytes, code = [(start, end)]
        s.md = Cs(CS_ARCH_ARM, CS_MODE_THUMB | CS_MODE_MCLASS | CS_MODE_V8)
        s.md.detail = True
        s.ins, s.funcs, s.unknown = {}, {}, {}

    def ok(s, a): return any(x <= a < y for x, y in s.code)
    def w32(s, a): return struct.unpack("<I", s.read(a, 4))[0]

    # ---- decoding
    def decode(s, a):
        while a not in s.ins and s.ok(a):
            n, last = 0, None
            for i in s.md.disasm(s.read(a, 1024), a):
                if i.address in s.ins: return
                m, _, suf = i.mnemonic.partition(".")
                cc = None
                if i.cc not in (0, 15) and not m.startswith("it"):
                    cc = m[-2:]; m = m[:-2]
                s.ins[i.address] = q = (i.address, i.size, m, suf, i.op_str, cc)
                n, last = n + 1, q
                if s.ends(q): return
            if not n: s.ins[a] = (a, 2, "udf", "", "", None); return
            a = last[0] + last[1]

    def ends(s, q):
        _, _, m, _, o, cc = q
        if m in ("tbb", "tbh", "udf"): return True
        if cc: return False
        return m in ("b", "bx") or (m in ("pop", "ldm") and "pc" in o) or (m in ("ldr", "mov") and o.startswith("pc"))

    def table(s, q):
        a, n, m, _, o, _ = q
        w = 2 if m == "tbh" else 1
        t, r, lim, k = a + 4, [], 1 << 32, 0
        while t + k * w < lim and k < 256:
            v = int.from_bytes(s.read(t + k * w, w), "little")
            if v == 0: break
            r.append(t + 2 * v); lim = min(lim, t + 2 * v); k += 1
        return r

    def walk(s, e, stops=()):
        """instructions reachable from e; branches to one of the stops leave the function"""
        seen, st, lab, out = set(), [e], {e}, set()
        while st:
            a, con = st.pop(), {}
            while a not in seen and s.ok(a) and (a == e or a not in stops):
                s.decode(a)
                q = s.ins.get(a)
                if q is None: break
                seen.add(a)
                _, n, m, _, o, cc = q
                to = [int(o.split("#")[1], 16)] if m in ("b", "cbz", "cbnz") else s.table(q) if m in ("tbb", "tbh") else []
                lab.update(to); st += to
                if m == "bl": out.add(int(o.split("#")[1], 16))
                if m == "ldr" and o.startswith("pc, [pc"): out.add(s.w32(s.lit(q)) & ~1)
                if m in ("movw", "movt"):           # an address put together for a jump (bx) further down
                    r, v = o.split(", #"); v = int(v, 0)
                    con[r] = [x | v << 16 for x in con.get(r, [])] if m == "movt" else (con.get(r, []) if cc else []) + [v]
                if m == "bx": out.update(v & ~1 for v in con.get(o, []) if v & 1)
                if s.ends(q): break
                a += n
        return seen, lab, out

    def build(s, entries):
        todo, known = [e for e in entries if s.ok(e)], set()
        while todo:                            # first find all functions ...
            e = todo.pop()
            if e in known: continue
            known.add(e)
            todo += [x for x in s.walk(e, known)[2] if s.ok(x) and x not in known]
        for e in known:                        # ... then cut the code at their entry points
            seen, lab, _ = s.walk(e, known)
            s.funcs[e] = (sorted(seen), lab)

    @staticmethod
    def lit(q):
        m = re.search(r"\[pc(?:, #(-?)(0x[0-9a-f]+|\d+))?\]", q[4])
        d = int(m[2], 0) if m[2] else 0
        return ((q[0] + 4) & ~3) + (-d if m[1] else d)

    # ---- operands
    @staticmethod
    def reg(x): return REG.get(x, x)
    @staticmethod
    def imm(x): return int(x[1:], 0)

    def val(s, x, q):
        x = x.strip()
        if x[0] == "#": return "%du" % (s.imm(x) & 0xffffffff)
        if x == "pc": return "%du" % (q[0] + 4)
        return s.reg(x)

    def shifted(s, ops, q):
        """[rm] or [rm, 'lsl #2'] -> (value, statement that sets the carry)"""
        v = s.val(ops[0], q)
        if len(ops) == 1:
            if ops[0][0] == "#":
                i = s.imm(ops[0]) & 0xffffffff
                b = i & 255
                rot = i > 255 and i not in (b * 0x10001, (i >> 8 & 255) * 0x1000100, b * 0x1010101)
                return v, "C=%d;" % (i >> 31) if rot else ""
            return v, ""
        if ops[1] == "rrx": return "((%s>>1)|(C<<31))" % v, "C=%s&1;" % v
        k, n = ops[1].split()
        n = s.imm(n)
        if n == 0: return v, ""
        c = "C=(%s>>%d)&1;" % (v, 32 - n if k == "lsl" else n - 1)
        if n == 32: return ("0u" if k == "lsr" else "((u32)((i32)%s>>31))" % v), c
        return {"lsl": "(%s<<%d)", "lsr": "(%s>>%d)", "asr": "((u32)((i32)%s>>%d))", "ror": "ror(%s,%d)"}[k] % (v, n), c

    def addr(s, ops, i, q):
        """memory operand at ops[i] -> (statements before, address, statements after)"""
        o = ops[i]
        p = [x.strip() for x in o.rstrip("!").strip("[]").split(",")]
        if p[0] == "pc": return "", "%du" % s.lit(q), ""
        b = s.reg(p[0])
        if len(p) == 1: e = b
        elif p[1][0] == "#": e = "(%s+%du)" % (b, s.imm(p[1]) & 0xffffffff)
        else: e = "(%s%s%s)" % (b, "-" if p[1][0] == "-" else "+", s.shifted([p[1].lstrip("-")] + p[2:], q)[0])
        if o.endswith("!"): return "ea=%s;" % e, "ea", "%s=ea;" % b
        if len(ops) > i + 1: return "ea=%s;" % b, "ea", "%s=ea+%s;" % (b, s.val(ops[i + 1], q))
        return "", e, ""

    @staticmethod
    def words(x):
        """registers of a list -> C names, one per word"""
        r = []
        for p in x.strip("{} ").split(","):
            p = p.strip()
            r += ["s%d" % (2 * int(p[1:])), "s%d" % (2 * int(p[1:]) + 1)] if p[0] == "d" else [REG.get(p, p)]
        return r

    # ---- one instruction
    def emit(s, q):
        t = s.body(q)
        if t is None or "r15" in t:
            s.unknown.setdefault(q[2] + "." + q[3], []).append(q[0])
            t = "trap(%du);" % q[0]
        return "if(%s){%s}" % (CC[q[5]], t) if q[5] else t

    def body(s, q):
        a, n, m, suf, o, cc = q
        R, V, nxt = s.reg, (lambda x: s.val(x, q)), a + n
        ops = [x.strip() for x in SPLIT.split(o)] if o else []
        if m.startswith("it") or m in ("nop", "dsb", "dmb", "isb", "pld", "cpsid", "cpsie", "hint", "yield"): return ";"
        if m == "udf": return "trap(%du);" % a
        # --- branches
        if m == "b": return s.go(int(ops[0][1:], 16))
        if m == "bl": return "r14=%du;%s" % (nxt | 1, s.call(int(ops[0][1:], 16)))
        if m == "blx": return "ea=%s;r14=%du;call(ea);" % (R(ops[0]), nxt | 1)
        if m == "bx": return "return;" if ops[0] == "lr" else "call(%s);return;" % R(ops[0])
        if m in ("cbz", "cbnz"): return "if(%s%s){%s}" % (R(ops[0]), "==0" if m == "cbz" else "!=0", s.go(int(ops[1][1:], 16)))
        if m in ("tbb", "tbh"):
            i = R(o.strip("[]").split(",")[1].strip())
            return "switch(%s){%sdefault:trap(%du);}" % (i, "".join("case %d:%s" % (k, s.go(x)) for k, x in enumerate(s.table(q))), a)
        # --- load and store
        W = {"ldr": "u32", "ldrb": "u8", "ldrh": "u16", "ldrsb": "i8", "ldrsh": "i16"}
        if m in W:
            x, e, y = s.addr(ops, 1, q)
            if ops[0] == "pc": return "%sea2=L(u32,%s);%s%sreturn;" % (x, e, y, "" if "sp" in o else "call(ea2);")
            return "%sea2=(u32)(i32)L(%s,%s);%s%s=ea2;" % (x, W[m], e, y, R(ops[0])) if y else "%s=(u32)(i32)L(%s,%s);" % (R(ops[0]), W[m], e)
        W = {"str": "u32", "strb": "u8", "strh": "u16"}
        if m in W:
            x, e, y = s.addr(ops, 1, q)
            return "%sS(%s,%s,%s);%s" % (x, W[m], e, R(ops[0]), y)
        if m == "ldrd":
            x, e, y = s.addr(ops, 2, q)
            return "%sea3=%s;ea2=L(u32,ea3+4);ea3=L(u32,ea3);%s%s=ea3;%s=ea2;" % (x, e, y, R(ops[0]), R(ops[1]))
        if m == "strd":
            x, e, y = s.addr(ops, 2, q)
            return "%sea3=%s;S(u32,ea3,%s);S(u32,ea3+4,%s);%s" % (x, e, R(ops[0]), R(ops[1]), y)
        if m in ("push", "pop", "vpush", "vpop") or re.fullmatch(r"v?(ld|st)m(ia|db)?", m):
            sp = m in ("push", "pop", "vpush", "vpop")
            b, w, l = ("r13", True, s.words(o)) if sp else (R(ops[0].rstrip("!")), ops[0].endswith("!"), s.words(ops[1]))
            st, down = "push" in m or "stm" in m, "push" in m or m.endswith("db")
            t = "ea=%s%s;" % (b, "-%d" % (4 * len(l)) if down else "")
            for i, x in enumerate(l):
                if x == "r15": continue
                t += "S(u32,ea+%d,%s);" % (4 * i, x) if st else "%s=L(u32,ea+%d);" % ("ea2" if x == b else x, 4 * i)
            if w: t += "%s=ea%s;" % (b, "" if down else "+%d" % (4 * len(l)))
            elif not st and b in l: t += "%s=ea2;" % b
            return t + ("return;" if "r15" in l else "")
        if m[0] == "v": return s.vfp(q, m, suf, ops)
        # --- data processing
        F = m[-1] == "s" and m[:-1] in DP
        if F: m = m[:-1]
        if m in ("cmp", "cmn", "tst", "teq"):
            y, c = s.shifted(ops[1:], q)
            x = V(ops[0])
            if m == "cmp": return "SUBF(%s,%s);" % (x, y)
            if m == "cmn": return "ADDF(%s,%s,0);" % (x, y)
            return c + "ea=%s%s%s;NZ(ea);" % (x, "&" if m == "tst" else "^", y)
        d = R(ops[0]) if ops else None
        nz = "NZ(%s);" % d if F else ""
        if m in ("movw", "mov", "mvn"):
            v, c = s.shifted(ops[1:], q)
            if m == "mvn": v = "~" + v
            if d == "r15": return "return;" if ops[1] == "lr" else "call(%s);return;" % v
            return (c if F else "") + "%s=%s;" % (d, v) + nz
        if m == "movt": return "%s=(%s&0xffff)|%du;" % (d, d, (s.imm(ops[1]) & 0xffff) << 16)
        if m == "adr": return "%s=%du;" % (d, s.imm(ops[1]) + ((a + 4) & ~3))
        if m in ("add", "addw", "sub", "subw", "rsb", "adc", "sbc", "and", "orr", "eor", "bic", "orn"):
            if len(ops) == 2 or (len(ops) == 3 and re.match(r"(lsl|lsr|asr|ror) |rrx", ops[2])): ops = [ops[0]] + ops
            y, c = s.shifted(ops[2:], q)
            x = "%du" % ((a + 4) & ~3) if ops[1] == "pc" else V(ops[1])
            if m in ("add", "addw"): return "%s=ADDF(%s,%s,0);" % (d, x, y) if F else "%s=%s+%s;" % (d, x, y)
            if m == "adc": return "%s=ADDF(%s,%s,C);" % (d, x, y) if F else "%s=%s+%s+C;" % (d, x, y)
            if m == "sbc": return "%s=ADDF(%s,~%s,C);" % (d, x, y) if F else "%s=%s+~%s+C;" % (d, x, y)
            if m in ("sub", "subw", "rsb"):
                if m == "rsb": x, y = y, x
                return "%s=SUBF(%s,%s);" % (d, x, y) if F else "%s=%s-%s;" % (d, x, y)
            return "ea=%s%s%s;%s%s=ea;%s" % (x, {"and": "&", "orr": "|", "eor": "^", "bic": "&~", "orn": "|~"}[m], y, c if F else "", d, nz)
        if m in ("lsl", "lsr", "asr", "ror"):
            if len(ops) == 2: ops = [ops[0]] + ops
            if ops[2][0] == "#":
                v, c = s.shifted([ops[1], m + " " + ops[2]], q)
                return (c if F else "") + "%s=%s;" % (d, v) + nz
            return "%s=sh_%s(%s,%s&255,%d);" % (d, m, R(ops[1]), R(ops[2]), F) + nz
        if m == "rrx": return "ea=(%s>>1)|(C<<31);%s%s=ea;%s" % (R(ops[1]), "C=%s&1;" % R(ops[1]) if F else "", d, nz)
        if m == "mul":
            if len(ops) == 2: ops = [ops[0]] + ops
            return "%s=%s*%s;" % (d, R(ops[1]), R(ops[2])) + nz
        rot = s.imm(ops.pop().split()[1]) if ops and ops[-1].startswith("ror ") else 0
        r = [R(x) for x in ops]
        if m == "mla": return "%s=%s*%s+%s;" % (d, r[1], r[2], r[3])
        if m == "mls": return "%s=%s-%s*%s;" % (d, r[3], r[1], r[2])
        if m == "sdiv": return "%s=sdiv(%s,%s);" % (d, r[-2], r[-1])
        if m == "udiv": return "%s=%s?%s/%s:0;" % (d, r[-1], r[-2], r[-1])
        lohi = "%s=(u32)l64;%s=(u32)(l64>>32);" % (r[0], r[1]) if len(r) > 1 else ""
        if m in ("smull", "umull", "smlal", "umlal"):
            T = "(i64)(i32)" if m[0] == "s" else "(u64)"
            acc = "+(((u64)%s<<32)|%s)" % (r[1], r[0]) if "lal" in m else ""
            return "l64=(u64)(%s%s*%s%s)%s;%s" % (T, r[2], T, r[3], acc, lohi)
        h = lambda x, c: "(i32)(i16)(%s%s)" % (x, ">>16" if c == "t" else "")
        if re.fullmatch(r"smul[bt][bt]", m):
            if len(r) == 2: r = [r[0]] + r
            return "%s=(u32)(%s*%s);" % (d, h(r[1], m[4]), h(r[2], m[5]))
        if re.fullmatch(r"smla[bt][bt]", m): return "%s=(u32)(%s*%s)+%s;" % (d, h(r[1], m[4]), h(r[2], m[5]), r[3])
        if re.fullmatch(r"smulw[bt]", m): return "%s=(u32)(((i64)(i32)%s*%s)>>16);" % (d, r[1], h(r[2], m[5]))
        if re.fullmatch(r"smlaw[bt]", m): return "%s=(u32)(((i64)(i32)%s*%s)>>16)+%s;" % (d, r[1], h(r[2], m[5]), r[3])
        if re.fullmatch(r"smlal[bt][bt]", m): return "l64=(((u64)%s<<32)|%s)+(u64)((i64)%s*%s);%s" % (r[1], r[0], h(r[2], m[5]), h(r[3], m[6]), lohi)
        if m in ("smuad", "smusd"): return "%s=(u32)(%s*%s%s%s*%s);" % (d, h(r[-2], "b"), h(r[-1], "b"), "+" if m == "smuad" else "-", h(r[-2], "t"), h(r[-1], "t"))
        if m == "smmls": return "%s=(u32)((((i64)(i32)%s<<32)-(i64)(i32)%s*(i32)%s)>>32);" % (d, r[3], r[1], r[2])
        if m in ("smmul", "smmulr"): return "%s=(u32)(((i64)(i32)%s*(i32)%s%s)>>32);" % (d, r[1], r[2], "+0x80000000LL" if m[-1] == "r" else "")
        if m in ("ubfx", "sbfx"):
            l, w = s.imm(ops[2]), s.imm(ops[3])
            return "%s=(%s>>%d)&%du;" % (d, r[1], l, (1 << w) - 1) if m[0] == "u" else "%s=(u32)((i32)(%s<<%d)>>%d);" % (d, r[1], 32 - l - w, 32 - w)
        if m == "bfi":
            l, w = s.imm(ops[2]), s.imm(ops[3]); k = ((1 << w) - 1) << l
            return "%s=(%s&~%du)|((%s<<%d)&%du);" % (d, d, k, r[1], l, k)
        if m == "bfc": return "%s&=~%du;" % (d, ((1 << s.imm(ops[2])) - 1) << s.imm(ops[1]))
        X = {"uxtb": "u8", "uxth": "u16", "sxtb": "i8", "sxth": "i16"}
        g = "ror(%s,%d)" % (r[-1], rot) if rot else r[-1] if r else ""
        if m in X: return "%s=(u32)(i32)(%s)%s;" % (d, X[m], g)
        if m in ("uxtab", "uxtah", "sxtab", "sxtah"): return "%s=%s+(u32)(i32)(%s)%s;" % (d, r[-2], X[m[:3] + m[4]], g)
        if m in ("ssat", "usat"): return "%s=%s(%s,%d);" % (d, m, s.shifted(ops[2:], q)[0], s.imm(ops[1]))
        if m == "clz": return "%s=clz(%s);" % (d, r[1])
        if m == "rbit": return "%s=__builtin_bitreverse32(%s);" % (d, r[1])
        if m == "rev": return "%s=__builtin_bswap32(%s);" % (d, r[1])
        if m == "rev16": return "%s=ror(__builtin_bswap32(%s),16);" % (d, r[1])
        if m in ("pkhbt", "pkhtb"):
            v = s.shifted(ops[2:], q)[0]
            return "%s=(%s&0xffff)|(%s&0xffff0000);" % ((d, r[1], v) if m == "pkhbt" else (d, v, r[1]))
        if m in ("qadd", "qsub"): return "%s=sat64((i64)(i32)%s%s(i32)%s);" % (d, r[1], "+" if m == "qadd" else "-", r[2])
        if m == "mrs": return "%s=0;" % d
        if m == "msr": return ";"
        return None

    def vfp(s, q, m, suf, ops):
        R = s.reg
        dbl = "f64" in suf.split(".")[0]
        lo, hi = (lambda x: "s%d" % (2 * int(x[1:]))), (lambda x: "s%d" % (2 * int(x[1:]) + 1))
        g = lambda x: "D(%s,%s)" % (lo(x), hi(x)) if x[0] == "d" else "F(%s)" % x
        st = lambda x, e: "l64=DI(%s);%s=(u32)l64;%s=(u32)(l64>>32);" % (e, lo(x), hi(x)) if x[0] == "d" else "%s=FI(%s);" % (x, e)
        if m in ("vldr", "vstr"):
            r = s.words(ops[0])
            f = "%s=L(u32,ea+%d);" if m == "vldr" else "S(u32,ea+%d,%s);"
            return "ea=%s;" % s.addr(ops, 1, q)[1] + "".join(f % ((z, 4 * i) if m == "vldr" else (4 * i, z)) for i, z in enumerate(r))
        if m == "vmov":
            if ops[-1][0] == "#": return st(ops[0], "%r%s" % (float(ops[1][1:]), "" if ops[0][0] == "d" else "f"))
            if len(ops) == 2:
                a, b = ops
                if "[" in a + b:
                    z = lambda x: s.words(x.split("[")[0])[int(x[-2])] if "[" in x else R(x)
                    return "%s=%s;" % (z(a), z(b))
                return st(a, g(b)) if a[0] == "d" else "%s=%s;" % (R(a), R(b))
            if len(ops) == 3:
                if ops[0][0] == "d": return "%s=%s;%s=%s;" % (lo(ops[0]), R(ops[1]), hi(ops[0]), R(ops[2]))
                return "%s=%s;%s=%s;" % (R(ops[0]), lo(ops[2]), R(ops[1]), hi(ops[2]))
            return "%s=%s;%s=%s;" % (R(ops[0]), R(ops[2]), R(ops[1]), R(ops[3]))
        if m == "vmrs": return "N=VN;Z=VZ;C=VC;V=VV;" if "apsr" in ops[0] else "%s=fpscr;" % R(ops[0])
        if m == "vmsr": return "fpscr=%s;" % R(ops[1])
        if m in ("vcmp", "vcmpe"): return "VCMP(%s,%s);" % (g(ops[0]), "0.0" if ops[1][0] == "#" else g(ops[1]))
        two = {"vadd": "+", "vsub": "-", "vmul": "*", "vdiv": "/", "vnmul": "*"}
        if m in two:
            if len(ops) == 2: ops = [ops[0]] + ops
            e = "%s%s%s" % (g(ops[1]), two[m], g(ops[2]))
            return st(ops[0], "-(%s)" % e if m == "vnmul" else e)
        if m in ("vfma", "vfms", "vfnma", "vfnms"):
            n1 = "-" if m in ("vfms", "vfnma") else ""; n2 = "-" if m in ("vfnma", "vfnms") else ""
            return st(ops[0], "%s(%s%s,%s,%s%s)" % ("fma_" if dbl else "fmaf_", n1, g(ops[1]), g(ops[2]), n2, g(ops[0])))
        if m in ("vmla", "vmls", "vnmla", "vnmls"):
            d = g(ops[0])
            return "{%s t_=%s*%s;%s}" % ("double" if dbl else "float", g(ops[1]), g(ops[2]), st(ops[0], {"vmla": "%s+t_", "vmls": "%s-t_", "vnmla": "-%s-t_", "vnmls": "-%s+t_"}[m] % d))
        if m == "vneg": return st(ops[0], "-" + g(ops[1]))
        if m == "vabs": return st(ops[0], "__builtin_fabs(%s)" % g(ops[1])) if dbl else "%s=%s&0x7fffffff;" % (ops[0], ops[1])
        if m == "vsqrt": return st(ops[0], "__builtin_sqrt%s(%s)" % ("" if dbl else "f", g(ops[1])))
        if m in ("vmaxnm", "vminnm"): return st(ops[0], "%s%s(%s,%s)" % (m, "_d" if dbl else "", g(ops[1]), g(ops[2])))
        if m.startswith("vsel"): return "if(%s){%s}else{%s}" % (CC[m[4:]], st(ops[0], g(ops[1])), st(ops[0], g(ops[2])))
        rnd = {"m": "floor", "p": "ceil", "z": "trunc", "a": "round", "n": "roundeven", "r": "roundeven", "x": "roundeven"}
        if m.startswith("vrint"): return st(ops[0], "__builtin_%s%s(%s)" % (rnd[m[5]], "" if dbl else "f", g(ops[1])))
        if m.startswith("vcvt") and m not in ("vcvtb", "vcvtt"):
            to, fr = suf.split(".")[:2]
            dst, src = ops[0], ops[1]
            sc = 2.0 ** s.imm(ops[2]) if len(ops) > 2 else None
            ty = "double" if to == "f64" else "float"
            if to[0] == "f" and fr[0] == "f": return st(dst, "(%s)%s" % (ty, g(src)))
            if to[0] == "f": return st(dst, "(%s)%s%s%s" % (ty, {"s32": "(i32)", "u32": "", "s16": "(i32)(i16)", "u16": "(u16)"}[fr], s.words(src)[0], "*(%s)%r" % (ty, 1 / sc) if sc else ""))
            e = "(double)" + g(src)
            if sc: e += "*%r" % sc
            if m[4:]: e = "__builtin_%s(%s)" % (rnd[m[4:]], e)
            if to[1:] == "16": e = "%s(%s,%s)" % ("clampd", e, "-32768,32767" if to[0] == "s" else "0,65535")
            return "%s=%s(%s);" % (s.words(dst)[0], "f2i" if to[0] == "s" else "f2u", e)
        return None

    # ---- output
    def go(s, t):
        if t in s.cur: return "goto L%x;" % t
        return "TAIL f_%x();" % t if t in s.funcs else "call(%du);return;" % (t | 1)

    def call(s, t): return "f_%x();" % t if t in s.funcs else "call(%du);" % (t | 1)

    def source(s):
        out = ["static void f_%x(void);" % e for e in s.funcs]
        for e, (body, lab) in sorted(s.funcs.items()):
            s.cur = set(body)
            lab = lab | {a + s.ins[a][1] for a, b in zip(body, body[1:]) if a + s.ins[a][1] != b}
            out.append("static void f_%x(void){" % e)
            if body[0] != e: out.append("goto L%x;" % e)
            for i, a in enumerate(body):
                q = s.ins[a]
                if a in lab: out.append("L%x:;" % a)
                out.append(s.emit(q))
                n = a + q[1]
                if not s.ends(q) and (i + 1 == len(body) or body[i + 1] != n): out.append(s.go(n))
            out.append("}")
        k = sorted(s.funcs)
        out.append("static const u32 KEY[]={%s};" % ",".join("%du" % x for x in k))
        out.append("static void(*const FUN[])(void)={%s};" % ",".join("f_%x" % x for x in k))
        return "\n".join(out) + "\n"

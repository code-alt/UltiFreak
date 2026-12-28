# SPDX-License-Identifier: MIT
"""Playable MiniFreak emulator: python tools/emulator/server.py [firmware.mnf]

Opens a page in the browser. Everything stays on this computer (127.0.0.1)."""
import base64, glob, hashlib, json, math, os, re, struct, subprocess, sys, threading, time, traceback, urllib.parse, webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = 8717
URL = "http://127.0.0.1:%d/" % PORT
HOME = os.path.expanduser("~")
FIRMWARE = os.path.join(HERE, "firmware")                     # ignored by git, except for its README.txt
NEXT = os.path.join(HOME, ".modfreak-emulator", "next.txt")
ARTURIA = [r"C:\ProgramData\Arturia\Analog Lab V\resources\MiniFreak V\resources\HardwarePresets", r"C:\ProgramData\Arturia\MiniFreak V\resources\HardwarePresets"]
WAVETABLES = r"C:\ProgramData\Arturia\Samples\MiniFreak V\Factory\WT\Factory"          # 24-bit, 512 values per cycle
SAMPLES = r"C:\ProgramData\Arturia\Samples\MiniFreak V\Factory\Samples\Factory"         # 12-bit, two values in three bytes
SAMPLE_TYPES = ("Sample", "Cloud Grains", "Hit Grains", "Frozen", "Skan", "Particle", "Lick", "Raster")

# preset name -> synth parameter (the order is the one of the firmware's table at 0x081b25a0)
NAMES = {}
def _n(first, text):
    for i, x in enumerate(text.split()): NAMES[x] = first + i
_n(1, "Osc1_CoarseTune Osc1_FineTune Osc1_Type Osc1_Param1 Osc1_Param2 Osc1_Param3 Osc1_Opt1 Osc1_Opt2 Osc1_Opt3 Osc1_Volume")
_n(11, "Osc2_CoarseTune Osc2_FineTune Osc2_Type Osc2_Param1 Osc2_Param2 Osc2_Param3 Osc2_Opt1 Osc2_Opt2 Osc2_Opt3 Osc2_Volume")
_n(21, "Osc_Glide Osc_GlideMode Osc_BendRange Vcf_Type Vcf_Cutoff Vcf_Resonance Vcf_EnvAmount Vca_Mod")
_n(29, "Env_Attack Env_Decay Env_Sustain Env_Release Env_AttackCurve Env_DecayCurve VeloMod_VCA VeloMod_Env VeloMod_Time")
_n(38, "CycEnv_Mode CycEnv_Rise CycEnv_Fall CycEnv_Hold CycEnv_RiseCurve CycEnv_FallCurve CycEnv_StageOrder CycEnv_TempoSync CycEnv_RetrigSrc")
for i, l in ((47, "LFO1"), (54, "LFO2")): _n(i, " ".join(l + x for x in ("_Wave", "_Rate", "_RateSync", "_SyncEn", "_SyncFilter", "_Loop", "_Retrig")))
_n(61, "Macro1_Value Macro2_Value")
for i, m in ((63, "Macro%d_Dest_"), (71, "Macro%d_Amount_")): _n(i, " ".join((m % k) + x for k in (1, 2) for x in ("0", "1", "2", "Last")))
_n(79, "Gen_NoteMode Gen_RetrigMode Gen_LegatoMode Gen_UnisonSpread Gen_UnisonCount Gen_PolyAlloc Gen_PolySteal Vibrato_Depth")
_n(87, " ".join("Mx_ColId_%s" % x for x in list(range(8)) + ["Last"]))
_n(96, " ".join("Mx_Dot_%s" % x for x in list(range(27)) + ["Last"]))
_n(124, " ".join("Mx_AssignDot_%s" % x for x in list(range(62)) + ["Last"]))
_n(187, "Gen_UnisonOn Mx_VeloAt Osc1_TuneModQuantize Osc2_TuneModQuantize Env_ReleaseCurve Vibrato_Amount_Global Vibrato_On Osc_Mixer_NonLinearity Osc_Glide_Sync")
_n(196, "Pitch1_Mod_On Pitch2_Mod_On VeloMod_EnvAmount MxDst_LFO1_Amp MxDst_LFO2_Amp MxDst_CycEnv_Amp Vibrato_Rate Kbd_Src Gen_UnisonMode Osc_Freerun")
BIPOLAR = {1, 2, 11, 12, 27, 196, 197} | set(range(63, 79)) | set(range(87, 187))
INIT = {"Osc1_CoarseTune": .5, "Osc1_FineTune": .5, "Osc1_Param1": .5, "Osc1_Volume": 1, "Osc2_CoarseTune": .5, "Osc2_FineTune": .5, "Osc2_Param1": .5,
        "Vcf_Cutoff": 1, "Vcf_EnvAmount": .5, "Env_Decay": .5, "Env_Sustain": .8, "Env_Release": .25, "CycEnv_Fall": .5, "CycEnv_RiseCurve": .5, "CycEnv_FallCurve": .5,
        "LFO1_Rate": .3, "LFO1_RateSync": .6296, "LFO1_Retrig": .25, "LFO2_Rate": .3, "LFO2_RateSync": .6296, "Osc_BendRange": .091, "Gen_NoteMode": .75, "Gen_RetrigMode": 1,
        "Gen_UnisonSpread": .0417, "Gen_UnisonCount": 1, "Vibrato_Depth": .0756, "Env_ReleaseCurve": .25, "Pitch1_Mod_On": .5, "Pitch2_Mod_On": .5, "Vibrato_Rate": .33,
        "MxDst_LFO1_Amp": 1, "MxDst_LFO2_Amp": 1, "MxDst_CycEnv_Amp": 1, "Osc_Freerun": 1}


KNOWN = {}
def fits(p):
    """all addresses are those of version 5.0.1, stock or modded"""
    k = p, os.path.getmtime(p)
    if k not in KNOWN:
        from engine import image
        try: KNOWN[k] = hashlib.sha256(image(p, "main_CM7")[0x35128:0x35328] + image(p, "main_CM4")[0x401DC:0x4025C]).hexdigest()[:16] == "12a19a43e9b3b4df"
        except Exception: KNOWN[k] = False
    return KNOWN[k]

def firmwares():
    """what lies in the firmware folder; the one last copied there or opened comes first"""
    r = [os.path.join(FIRMWARE, n) for n in (os.listdir(FIRMWARE) if os.path.isdir(FIRMWARE) else []) if n.lower().endswith((".mnf", ".zip"))]
    return sorted(filter(fits, r), key=lambda p: max(os.path.getmtime(p), os.path.getctime(p)), reverse=True)

def keep(name, data):
    """put a firmware from the page into the firmware folder -> path; ValueError says what is wrong with it"""
    base = re.sub(r'[<>:"/\\|?*\x00-\x1f]', "_", os.path.basename(name.replace("\\", "/")))
    base = re.sub(r"\.(mnf|zip)$", "", base, flags=re.I).strip(" .")[:120] or "firmware"
    os.makedirs(FIRMWARE, exist_ok=True)
    t = os.path.join(FIRMWARE, "new.tmp")
    try:
        with open(t, "wb") as f: f.write(data)
        if not fits(t):
            from engine import image
            try: image(t, "main_CM7")
            except Exception: raise ValueError("This is not a MiniFreak firmware file. It has to be the .mnf or .zip from Arturia, or one from the web patcher.")
            raise ValueError("This is a different firmware version. The emulator only plays 5.0.1, stock or modded.")
        for i in range(1, 1000):
            p = os.path.join(FIRMWARE, base + (" (%d)" % i if i > 1 else "") + ".mnf")
            if not os.path.exists(p): os.replace(t, p); return p
            with open(p, "rb") as f:
                if f.read() == data: return p                 # already here
    finally:
        if os.path.exists(t): os.remove(t)
    raise ValueError("The file could not be saved.")

def presets():
    r = {}
    for d in ARTURIA:
        for p in glob.glob(d + "/**/*.mnfx", recursive=True): r.setdefault(os.path.basename(p), p)
        if r: break
    for p in glob.glob(HOME + "/Downloads/*.mnfx"): r.setdefault(os.path.basename(p), p)
    return [r[k] for k in sorted(r, key=str.lower)]

def sounds(folder): return {os.path.splitext(os.path.basename(x))[0]: x for x in sorted(glob.glob(folder + "/*.raw*"), key=str.lower)}

def read_wavetable(b):
    """-> 32-bit values, as the audio chip wants them"""
    n = len(b) // 1536 * 1536
    r = bytearray(n // 3 * 4)
    for i in range(3): r[i + 1::4] = b[i:n:3]
    return bytes(r)

def read_sample(b):
    r = []
    for x, y, z in zip(b[0::3], b[1::3], b[2::3]):
        for v in (x << 4 | z & 15, y << 4 | z >> 4): r.append((v - 4096 if v & 2048 else v) * 16)
    return struct.pack("<%dh" % len(r), *r)

def read_preset(p):
    t = open(p, encoding="latin1").read()
    return {m[1]: float(m[2]) for m in re.finditer(r"(?<= )\d+ ([A-Za-z]\w*) (-?[\d.]+(?:e[+-]?\d+)?)(?= )", t)}

def value(n, x):
    v = round(x * 65535) - 32768 if n in BIPOLAR else round(x * 32767)
    return max(-32768, min(32767, v))


class Session:
    """one firmware and its state"""
    def __init__(s, path, say):
        from engine import Synth
        s.path, s.lock = path, threading.RLock()
        s.synth = Synth(path, say)
        s.c = s.synth.control
        s.values, s.held, s.kind = {}, set(), None
        s.types = [s.c.types(1), s.c.types(2)]
        s.fast = s.c.text(s.c.call(0x0817ABD4, s.c.UI, 48, 32764)).endswith("Hz")   # mod 005: LFO rates behind 100
        s.shapes = s.c.r32(0x081440F0) != 0xFC56F7FF           # mod 015: delay, hold, slope and release delay
        s.sound = [(sweep(), "Built-in"), (pluck(), "Built-in pluck")]
        s.preset({}, "Init")

    def load(s, kind, pcm, name):
        """the synth has one place for a wavetable (kind 0) or a sample (kind 1); both are kept here"""
        s.sound[kind] = (pcm[:0xF0000], name)
        if s.kind == kind: s.kind = None
        s.choose()

    def choose(s):
        """oscillator 1 decides which of the two is in memory, as on the synth"""
        from engine import SAMPLE
        names = [t[min(range(len(t)), key=lambda k: abs(t[k][0] - s.values.get(n, 0)))][1] for t, n in zip(s.types, (3, 13))]
        kind = next((0 if x == "Wavetable" else 1 for x in names if x == "Wavetable" or x in SAMPLE_TYPES), s.kind or 0)
        if kind == s.kind: return
        s.kind = kind
        pcm = s.sound[kind][0]
        s.synth.audio.put(SAMPLE, pcm + bytes(max(0, 0x20000 - len(pcm))))
        s.synth.audio.put(0x2001B1E4, struct.pack("<IIB", len(pcm) if kind == 0 else len(pcm) // 2, SAMPLE, 1))
        for n, x in zip((3, 13), names):                      # the length is read when the type changes
            if x == "Wavetable" or x in SAMPLE_TYPES:
                keep = [(k, s.c.get(k)) for k in range(n + 1, n + 7)]
                s.synth.set(n, 0)
                s.synth.early += s.synth.audio.render(2, s.synth.ftype)
                s.synth.set(n, s.values[n])
                for k, v in keep: s.synth.set(k, v)

    def put(s, n, v):
        s.values[n] = v
        s.synth.set(n, v)
        if n in (3, 13):                                      # the synth now recalls or presets the knobs of this type
            for k in range(n + 1, n + 7): s.values[k] = s.c.get(k)
            s.choose()

    def preset(s, p, name):
        s.panic()
        q = dict.fromkeys(NAMES, 0.0)
        for k in q:
            if NAMES[k] in BIPOLAR: q[k] = .5
        q.update(INIT)
        q.update({k: v for k, v in p.items() if k in NAMES})
        for k in sorted(q, key=NAMES.get): s.put(NAMES[k], value(NAMES[k], q[k]))
        s.name = name
        s.fresh = True                                        # these are the values a double click goes back to
        s.synth.audio.render(24, s.synth.ftype)

    def note(s, n, v, on):
        if on: s.held.add(n)
        else: s.held.discard(n)
        s.synth.note(n, v, on)

    def panic(s):
        for n in list(s.held): s.synth.note(n, 0, 0)
        s.held.clear()

    def view(s):
        """everything the page shows; the names and values of the oscillator knobs come from the firmware"""
        c, v = s.c, s.values
        r = {"values": v, "fast": s.fast, "shapes": s.shapes, "ftype": s.synth.ftype, "fresh": s.fresh, "preset": s.name, "sound": [x[1] for x in s.sound], "kind": s.kind,
             "text": {n: c.value(n) for n in TEXTS}, "name": {n: c.label(n) for n in TEXTS}}
        for i, n in ((0, 3), (1, 13)):
            r["type%d" % (i + 1)] = min(range(len(s.types[i])), key=lambda k: abs(s.types[i][k][0] - v[n]))
        s.fresh = False
        return r


TEXTS = (4, 5, 6, 10, 14, 15, 16, 20)


def sweep():
    """a wavetable from a sine to a saw, for computers without MiniFreak V"""
    r = []
    for c in range(16):
        w = [sum(math.sin(2 * math.pi * k * i / 512) / k for k in range(1, 2 + c * 4)) for i in range(512)]
        m = max(map(abs, w)); r += [int(x / m * 1.4e9) for x in w]
    return struct.pack("<%di" % len(r), *r)


def pluck():
    """a plucked string for the sample engines, so that they make a sound without a file"""
    import random
    random.seed(4)
    n, d = 48000, 183
    b, o = [random.uniform(-1, 1) for _ in range(d)], []
    for i in range(n):
        x = b[i % d]; b[i % d] = .998 * .5 * (x + b[(i + 1) % d]); o.append(int(max(-1, min(1, x)) * 24000))
    return struct.pack("<%dh" % n, *o)


class Hub:
    def __init__(s): s.session, s.busy, s.error, s.path, s.first, s.since = None, "", "", None, False, time.time()

    def say(s, t):
        """the next step; the page asks for it. Translating means that this firmware is new here"""
        from engine import STEPS
        s.busy, s.first = t, s.first or t == STEPS[1]
        print("  " + t + (" (usually two to four minutes in total, only once per firmware)" if t == STEPS[1] else ""), flush=True)

    def open(s, path):
        """a new firmware needs a new process, because the audio code owns a fixed address range"""
        from engine import STEPS
        s.path, s.since = path, time.time()
        print(os.path.basename(path), flush=True)
        s.say(STEPS[0])
        def work():
            try:
                if not os.path.isfile(path): s.error = "The file was not found: " + path
                elif not fits(path): s.error = os.path.basename(path) + " is not a MiniFreak 5.0.1 firmware. The emulator only plays 5.0.1, stock or modded."
                else: s.session = Session(path, s.say)
                print("  " + (s.error or "Ready"), flush=True)
            except Exception as e:
                traceback.print_exc()
                s.error = "%s: %s" % (type(e).__name__, e)
            s.busy = ""
        threading.Thread(target=work, daemon=True).start()

HUB = Hub()


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    def log_message(s, *a): pass

    def local(s):
        ok = ("127.0.0.1:%d" % PORT, "localhost:%d" % PORT)
        o = s.headers.get("Origin")
        return s.headers.get("Host") in ok and (not o or o.split("//")[-1] in ok)

    def reply(s, body, kind="application/json", code=200):
        if not isinstance(body, bytes): body = json.dumps(body).encode()
        s.send_response(code)
        s.send_header("Content-Type", kind); s.send_header("Content-Length", str(len(body))); s.send_header("Cache-Control", "no-store")
        s.end_headers(); s.wfile.write(body)

    def do_GET(s):
        if not s.local(): return s.reply({"error": "local use only"}, code=403)
        p = s.path.split("?")[0]
        if p == "/": return s.reply(open(os.path.join(HERE, "index.html"), "rb").read(), "text/html; charset=utf-8")
        if p == "/worklet.js": return s.reply(WORKLET.encode(), "text/javascript")
        if p == "/status":
            from engine import STEPS
            h = HUB.session
            return s.reply({"empty": not HUB.path, "first": HUB.first, "steps": STEPS, "seconds": int(time.time() - HUB.since), "busy": HUB.busy, "error": HUB.error, "ready": bool(h), "firmware": os.path.basename(HUB.path or ""), "firmwares": [os.path.basename(x) for x in firmwares()],
                            "presets": [os.path.splitext(os.path.basename(x))[0] for x in presets()],
                            "wavetables": list(sounds(WAVETABLES)), "samples": list(sounds(SAMPLES)),
                            "types": [[t[1] for t in x] for x in h.types] if h else None})
        if p == "/ws": return s.socket()
        s.reply({"error": "not found"}, code=404)

    def do_POST(s):
        """a firmware from the page: /firmware?name=..."""
        s.close_connection = True
        if not s.local(): return s.reply({"error": "local use only"}, code=403)
        u = urllib.parse.urlsplit(s.path)
        n = int(s.headers.get("Content-Length") or 0)
        if u.path != "/firmware": return s.reply({"error": "not found"}, code=404)
        if not 0 < n <= 64_000_000: return s.reply({"error": "This is not a MiniFreak firmware file: its size is wrong."}, code=400)
        data = s.rfile.read(n)
        if HUB.busy: return s.reply({"error": "Another firmware is still loading. Try again when it is ready."}, code=409)
        try: p = keep(urllib.parse.parse_qs(u.query).get("name", [""])[0], data)
        except (ValueError, OSError) as e: return s.reply({"error": str(e)}, code=400)
        s.reply({"name": os.path.basename(p)}); s.wfile.flush()
        restart(p)

    # ---- websocket
    def socket(s):
        k = s.headers.get("Sec-WebSocket-Key")
        if not k: return s.reply({"error": "websocket only"}, code=400)
        s.send_response(101)
        s.send_header("Upgrade", "websocket"); s.send_header("Connection", "Upgrade")
        s.send_header("Sec-WebSocket-Accept", base64.b64encode(hashlib.sha1((k + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").encode()).digest()).decode())
        s.end_headers()
        s.close_connection = True
        try:
            while True:
                m = s.receive()
                if m is None: break
                s.handle_message(m)
        except (ConnectionError, OSError): pass
        finally:
            h = HUB.session
            if h:
                with h.lock: h.panic()

    def receive(s):
        data = b""
        while True:
            h = s.rfile.read(2)
            if len(h) < 2: return None
            op, n = h[0] & 15, h[1] & 127
            if n == 126: n = struct.unpack(">H", s.rfile.read(2))[0]
            elif n == 127: n = struct.unpack(">Q", s.rfile.read(8))[0]
            if n > 8_000_000: return None
            mask = s.rfile.read(4)
            b = s.rfile.read(n)
            if n: b = (int.from_bytes(b, "little") ^ int.from_bytes((mask * (n // 4 + 1))[:n], "little")).to_bytes(n, "little")
            if op == 8: return None
            if op in (9, 10): continue
            data += b
            if h[0] & 128: return data

    def send(s, b, op=2):
        if isinstance(b, dict): b, op = json.dumps(b).encode(), 1
        n = len(b)
        s.wfile.write(bytes([128 | op]) + (bytes([n]) if n < 126 else b"\x7e" + struct.pack(">H", n) if n < 65536 else b"\x7f" + struct.pack(">Q", n)) + b)

    def handle_message(s, b):
        h = HUB.session
        if b[:1] == b"S":                                     # a sample: 16-bit mono
            n = b[1]
            with h.lock: h.load(1, b[2 + n:], b[2:2 + n].decode("utf-8", "replace")); s.send({"view": h.view()})
            return
        m = json.loads(b)
        if not h: return
        t = m["t"]
        with h.lock:
            if t == "pull": return s.send(h.synth.render(min(96, m["n"])))
            if t == "note": return h.note(m["n"], m["v"], m["on"])
            if t == "levels": return s.send({"levels": h.synth.audio.levels()})
            if t == "gain": return h.synth.audio.d.host_set(m["v"], m.get("dry", 0))
            if t == "set":
                h.put(m["p"], m["v"])
            elif t == "type":
                o = m["o"]; h.put(13 if o else 3, h.types[o][m["i"]][0])
            elif t == "filter":
                h.c.button(44); h.put(24, h.c.get(24))
            elif t == "preset":
                f = {os.path.splitext(os.path.basename(x))[0]: x for x in presets()}.get(m["name"])
                h.preset(read_preset(f) if f else {}, m["name"] if f else "Init")
            elif t == "sound":
                f = sounds(SAMPLES if m["kind"] else WAVETABLES).get(m["name"])
                if f: h.load(m["kind"], (read_sample if m["kind"] else read_wavetable)(open(f, "rb").read()), m["name"])
            elif t == "hello": h.fresh = True
            elif t == "panic": h.panic(); return
            elif t == "firmware":
                f = {os.path.basename(x): x for x in firmwares()}.get(m["name"])
                if f: s.send({"restart": 1}); restart(f)
                return
            s.send({"view": h.view()})


def restart(path):
    """tell the parent process (main) which firmware comes next"""
    os.makedirs(os.path.dirname(NEXT), exist_ok=True)
    with open(NEXT, "w", encoding="utf-8") as f: f.write(path)
    try: os.utime(path)                                       # comes first at the next start
    except OSError: pass
    os._exit(3)

WORKLET = """
class P extends AudioWorkletProcessor{
 constructor(){super();this.q=[];this.pos=0;this.have=0;this.want=0;this.on=false;this.miss=0;
  this.port.onmessage=e=>{if(e.data==='reset'){this.q=[];this.pos=this.have=this.want=0;this.on=false;return}const a=new Float32Array(e.data);this.q.push(a);this.have+=a.length;this.want-=a.length}}
 process(_,out){const o=out[0][0];let i=0;
  if(this.on||this.have>=TARGET*.6){this.on=true;
   while(i<o.length&&this.q.length){const b=this.q[0],n=Math.min(o.length-i,b.length-this.pos);o.set(b.subarray(this.pos,this.pos+n),i);i+=n;this.pos+=n;this.have-=n;if(this.pos>=b.length){this.q.shift();this.pos=0}}
   if(i<o.length){this.on=false;this.miss++}}
  for(let c=1;c<out[0].length;c++)out[0][c].set(o);
  const need=TARGET-this.have-this.want;
  if(need>=384){const n=need>>4;this.want+=n*16;this.port.postMessage({n:n,miss:this.miss})}
  if(this.want>0&&this.have===0&&currentTime-this.t>1){this.want=0} if(this.have>0||!this.t)this.t=currentTime;
  return true}}
const TARGET=2048;registerProcessor('synth',P);
"""


class Server(ThreadingHTTPServer):
    allow_reuse_address = False                               # on Windows, reuse would let two emulators share the port
    daemon_threads = True
    def handle_error(s, request, address):
        if not isinstance(sys.exc_info()[1], ConnectionError): traceback.print_exc()


def serve(f, browser):
    try: srv = Server(("127.0.0.1", PORT), Handler)
    except OSError:
        webbrowser.open(URL)
        return print("The emulator is already running: " + URL)
    if f: HUB.open(f)
    if browser: webbrowser.open(URL)
    srv.serve_forever()


def main():
    for o in (sys.stdout, sys.stderr): o.reconfigure(errors="replace")   # any file name can be printed
    a = [x for x in sys.argv[1:] if not x.startswith("--")]
    f = a[0] if a else next(iter(firmwares()), "")
    if "--child" in sys.argv: return serve(f, "--browser" in sys.argv)
    print("MiniFreak emulator: %s\nClose this window to stop it." % URL)
    browser = [] if "--no-browser" in sys.argv else ["--browser"]
    while True:                                               # a new firmware needs a new process
        k = subprocess.call([sys.executable, os.path.abspath(__file__), "--child"] + browser + ([f] if f else []))
        if k != 3: return k
        f, browser = open(NEXT, encoding="utf-8").read(), []


if __name__ == "__main__":
    try: sys.exit(main())
    except KeyboardInterrupt: pass

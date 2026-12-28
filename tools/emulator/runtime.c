/* SPDX-License-Identifier: MIT -- interface of the recompiled code (included behind it) */
#define NF ((u32)(sizeof KEY / sizeof *KEY))
static struct { u32 a; void (*f)(void); } hot[4096];

static __attribute__((noinline)) void lookup(u32 a) {
    u32 lo = 0, hi = NF;
    while (lo < hi) { u32 m = (lo + hi) / 2; if (KEY[m] < a) lo = m + 1; else hi = m; }
    if (lo == NF || KEY[lo] != a) stop(2, a);
    u32 h = (a >> 1) & 4095;
    hot[h].a = a; hot[h].f = FUN[lo];
    FUN[lo]();
}
static void call(u32 a) {
    a &= ~1u;
    u32 h = (a >> 1) & 4095;
    if (hot[h].f && hot[h].a == a) hot[h].f(); else lookup(a);
}

/* run one function; returns 0 or the kind of fault */
static __attribute__((noinline)) u32 enter(u32 f, u32 sp) {
    if (__builtin_setjmp(jb)) return fault_kind;
    r13 = sp; r14 = 0xfffffff1u;
    call(f);
    return 0;
}
__declspec(dllimport) void *__stdcall VirtualAlloc(void *, size_t, u32, u32);
API int mem_open(void) { return VirtualAlloc((void *)MB, 0x100000000ull, 0x2000, 1) != 0; }
API int mem_map(u32 a, u32 n) { return VirtualAlloc((void *)(MB + a), n, 0x1000, 4) != 0; }
API void mem_put(u32 a, const void *p, u32 n) { memcpy((void *)(MB + a), p, n); }
API void mem_get(u32 a, void *p, u32 n) { memcpy(p, (void *)(MB + a), n); }
API u32 run(u32 f, u32 sp) { return enter(f, sp); }
API u32 fault(void) { return fault_at; }
API void regs(u32 a, u32 b, u32 c, u32 d) { r0 = a; r1 = b; r2 = c; r3 = d; }
API u32 result(void) { return r0; }

/* SPDX-License-Identifier: MIT -- run-time part of the recompiled code */
#include <stdint.h>
#include <string.h>
typedef uint32_t u32; typedef int32_t i32; typedef uint16_t u16; typedef int16_t i16;
typedef uint8_t u8; typedef int8_t i8; typedef uint64_t u64; typedef int64_t i64;
#ifndef MB
#define MB 0x20000000000ull   /* host address of guest address 0 */
#endif
#define API __declspec(dllexport)
typedef u32 __attribute__((aligned(1), may_alias)) m_u32; typedef u16 __attribute__((aligned(1), may_alias)) m_u16;
typedef i16 __attribute__((aligned(1), may_alias)) m_i16; typedef u8 __attribute__((may_alias)) m_u8; typedef i8 __attribute__((may_alias)) m_i8;
#define L(t, a) (*(m_##t *)(MB + (u32)(a)))
#define S(t, a, v) (*(m_##t *)(MB + (u32)(a)) = (t)(v))
static u32 r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, r12, r13, r14, ea, ea2, ea3, fpscr;
static u32 s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11, s12, s13, s14, s15, s16, s17, s18, s19, s20, s21, s22, s23, s24, s25, s26, s27, s28, s29, s30, s31;
static u32 N, Z, C, V, VN, VZ, VC, VV; static u64 l64;
static inline float F(u32 x) { float f; memcpy(&f, &x, 4); return f; }
static inline u32 FI(float f) { u32 x; memcpy(&x, &f, 4); return x; }
static inline double D(u32 a, u32 b) { u64 x = ((u64)b << 32) | a; double d; memcpy(&d, &x, 8); return d; }
static inline u64 DI(double d) { u64 x; memcpy(&x, &d, 8); return x; }
static inline u32 ror(u32 x, u32 n) { n &= 31; return n ? (x >> n) | (x << (32 - n)) : x; }
#define NZ(x) (N = (x) >> 31, Z = (x) == 0)
static inline u32 ADDF(u32 a, u32 b, u32 c) { u64 r = (u64)a + b + c; u32 x = (u32)r; C = (u32)(r >> 32); V = (~(a ^ b) & (a ^ x)) >> 31; NZ(x); return x; }
static inline u32 SUBF(u32 a, u32 b) { u32 x = a - b; C = a >= b; V = ((a ^ b) & (a ^ x)) >> 31; NZ(x); return x; }
static inline u32 sh_lsl(u32 x, u32 n, int s) { if (!n) return x; if (s) C = n > 32 ? 0 : (x >> (32 - n)) & 1; return n > 31 ? 0 : x << n; }
static inline u32 sh_lsr(u32 x, u32 n, int s) { if (!n) return x; if (s) C = n > 32 ? 0 : (x >> (n - 1)) & 1; return n > 31 ? 0 : x >> n; }
static inline u32 sh_asr(u32 x, u32 n, int s) { if (!n) return x; if (n > 31) { if (s) C = x >> 31; return (u32)((i32)x >> 31); } if (s) C = (x >> (n - 1)) & 1; return (u32)((i32)x >> n); }
static inline u32 sh_ror(u32 x, u32 n, int s) { if (!n) return x; x = ror(x, n); if (s) C = x >> 31; return x; }
static inline u32 sdiv(u32 a, u32 b) { return !b ? 0 : (a == 0x80000000u && b == ~0u) ? a : (u32)((i32)a / (i32)b); }
static inline u32 clz(u32 x) { return x ? (u32)__builtin_clz(x) : 32; }
static inline u32 ssat(u32 v, int b) { i32 x = (i32)v, m = (i32)((1u << (b - 1)) - 1); return (u32)(x > m ? m : x < -m - 1 ? -m - 1 : x); }
static inline u32 usat(u32 v, int b) { i32 x = (i32)v; u32 m = b > 31 ? 0x7fffffff : (1u << b) - 1; return x < 0 ? 0 : (u32)x > m ? m : (u32)x; }
static inline u32 sat64(i64 x) { return (u32)(x > 2147483647LL ? 2147483647LL : x < -2147483648LL ? -2147483648LL : x); }
static inline float fmaf_(float a, float b, float c) { return __builtin_fmaf(a, b, c); }
static inline double fma_(double a, double b, double c) { return __builtin_fma(a, b, c); }
static inline float vmaxnm(float a, float b) { return a != a ? b : b != b ? a : a > b ? a : b; }
static inline float vminnm(float a, float b) { return a != a ? b : b != b ? a : a < b ? a : b; }
static inline double vmaxnm_d(double a, double b) { return a > b ? a : b; }
static inline double vminnm_d(double a, double b) { return a < b ? a : b; }
static inline u32 f2i(double x) { return x != x ? 0 : x >= 2147483647.0 ? 0x7fffffffu : x <= -2147483648.0 ? 0x80000000u : (u32)(i32)x; }
static inline double clampd(double x, double a, double b) { return x != x ? 0 : x < a ? a : x > b ? b : x; }
static inline u32 f2u(double x) { return !(x > 0) ? 0 : x >= 4294967295.0 ? 0xffffffffu : (u32)x; }
#define VCMP(a, b) do { double x_ = (a), y_ = (b); int un = x_ != x_ || y_ != y_; VN = !un && x_ < y_; VZ = !un && x_ == y_; VC = un || x_ >= y_; VV = un; } while (0)

/* a missing function (1 = code that was not translated, 2 = unknown call target) ends the run */
static u32 fault_kind, fault_at; static void *jb[5];
static __attribute__((noreturn, noinline)) void stop(u32 k, u32 a) { fault_kind = k; fault_at = a; __builtin_longjmp(jb, 1); }
static __attribute__((noreturn, noinline, cold)) void trap(u32 a) { stop(1, a); }
static void call(u32 a);
#define TAIL __attribute__((musttail)) return

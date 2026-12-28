/* SPDX-License-Identifier: MIT
 * What the synth does behind the audio chip: analog filter, VCA and mix. A model, not a measurement. */
#define IRQ 0xfcu
#define DMA_LEFT 0x40020414u   /* DMA transfers left: tells the interrupt which half of its double buffers is free */
#define VPTR 0x20000018u       /* six pointers to the finished samples of the voices */
#define VCV 0x38000440u        /* per voice, 0x30 bytes apart: cutoff, resonance, -, VCA (0-1) */
static inline float LF(u32 a) { return *(float __attribute__((may_alias)) *)(MB + a); }

static struct { double a, b; float cut, res, vca; } vc[6];
static float hist[2][64]; static int hpos;
static float gain = 0.5f, level[6], scope[6]; static int bypass, half;
API void host_set(float g, int b) { gain = g; bypass = b; }
API void host_levels(float *p) { for (int i = 0; i < 6; i++) p[i] = level[i], p[i + 6] = vc[i].cut, p[i + 12] = vc[i].res; }
API void host_reset(void) { half = 0; memset(vc, 0, sizeof vc); memset(hist, 0, sizeof hist); }

static inline double tanpi_(double x) {          /* tan(pi x), 0 <= x < 0.45 */
    double y = 3.14159265358979 * x, z = y * y;
    return y * (945 - 105 * z + z * z) / (945 - 420 * z + 15 * z * z);
}
static double pow2(double x) { return __builtin_exp2(x); }

/* 63-tap half band for 96 -> 48 kHz */
static float fir[63]; static int ready;
static void setup(void) {
    double s = 0;
    for (int i = 0; i < 63; i++) {
        double n = i - 31, w = 0.42 - 0.5 * __builtin_cos(6.28318530718 * (i + 0.5) / 63) + 0.08 * __builtin_cos(12.5663706144 * (i + 0.5) / 63);
        fir[i] = (float)(w * (n == 0 ? 0.47 : __builtin_sin(3.14159265359 * 0.47 * n) / (3.14159265359 * n)));
        s += fir[i];
    }
    for (int i = 0; i < 63; i++) fir[i] /= (float)s;
    ready = 1;
}

/* n interrupts of 32 samples at 96 kHz -> 16 n samples at 48 kHz, plus the raw voices if wanted.
 * type: the seven filter types as output bits 1 = low, 2 = band, 4 = high */
API u32 render(int n, int type, float *out, float *raw) {
    static const int BITS[7] = {1, 2, 4, 5, 3, 6, 7};
    int bits = BITS[type < 0 || type > 6 ? 0 : type];
    if (!ready) setup();
    for (int k = 0; k < n; k++) {
        half ^= 1;
        *(volatile u32 *)(MB + DMA_LEFT) = half ? 0x100 : 0x40;
        u32 f = enter(IRQ | 1, 0x20020000u);
        if (f) return f;
        float mix[32] = {0};
        for (int v = 0; v < 6; v++) {
            u32 p = L(u32, VPTR + 4 * v), c = VCV + 0x30 * v;
            float c1 = LF(c), r1 = LF(c + 4), a1 = LF(c + 12), pk = 0;
            float c0 = vc[v].cut, q0 = vc[v].res, a0 = vc[v].vca;
            double s1_ = vc[v].a, s2_ = vc[v].b;
            if (raw) for (int i = 0; i < 32; i++) raw[(k * 32 + i) * 6 + v] = LF(p + 4 * i);
            if (a0 < 1e-5f && a1 < 1e-5f) { s1_ *= .9; s2_ *= .9; }
            else {
                /* cutoff: 0-1 = about 30 Hz to 20 kHz, exponential */
                double g = 0, step = 0; int m = 0;
                for (int i = 0; i < 32; i++) {
                    float t = (i + 1) / 32.f, x = LF(p + 4 * i), y;
                    if ((i & 7) == 0) {
                        double hz = 30.0 * pow2((c0 + (c1 - c0) * (i + 8) / 32.0) * 9.38), g1 = tanpi_((hz > 20000 ? 20000 : hz) / 96000);
                        if (!m) { hz = 30.0 * pow2(c0 * 9.38); g = tanpi_((hz > 20000 ? 20000 : hz) / 96000); m = 1; }
                        step = (g1 - g) / 8;
                    }
                    g += step;
                    if (bypass) y = x;
                    else {
                        double r = q0 + (r1 - q0) * t, kq = 1.9 - 1.88 * r, in = x * (1 - .35 * r);
                        double hp = (in - (kq + g) * s1_ - s2_) / (1 + g * (g + kq)), bp = g * hp + s1_, lp = g * bp + s2_;
                        s1_ = g * hp + bp; s2_ = g * bp + lp;
                        s1_ = s1_ / (1 + .02 * (s1_ < 0 ? -s1_ : s1_));       /* keeps strong resonance in bounds */
                        y = (float)((bits & 1 ? lp : 0) + (bits & 2 ? bp : 0) + (bits & 4 ? hp : 0));
                    }
                    y *= a0 + (a1 - a0) * t;
                    if (y != y) { y = 0; s1_ = s2_ = 0; }
                    float q = y < 0 ? -y : y; if (q > pk) pk = q;
                    mix[i] += y;
                }
            }
            vc[v].a = s1_; vc[v].b = s2_; vc[v].cut = c1; vc[v].res = r1; vc[v].vca = a1;
            level[v] = pk > level[v] ? pk : level[v] * .9995f;
        }
        for (int i = 0; i < 32; i++) {
            float x = mix[i] * gain;
            hist[0][hpos] = x; hpos = (hpos + 1) & 63;
            if (i & 1) {
                double s = 0;
                for (int j = 0; j < 63; j++) s += fir[j] * hist[0][(hpos - 1 - j) & 63];
                float a = s < 0 ? -s : s;
                if (a > .8f) { float e = (a - .8f) / .2f; a = .8f + .2f * (e / (1 + e)); }   /* soft limit */
                *out++ = s < 0 ? -a : a;
            }
        }
    }
    return 0;
}

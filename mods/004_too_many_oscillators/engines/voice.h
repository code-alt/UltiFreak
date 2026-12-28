// SPDX-License-Identifier: MIT
// Vowel formants, shared by Choir and Vowel
#pragma once
static const float formant[5][4] = {
  {350.0f, 640.0f, 2550.0f, 3300.0f},  // U
  {430.0f, 820.0f, 2650.0f, 3300.0f},  // O
  {720.0f, 1150.0f, 2800.0f, 3500.0f}, // A
  {440.0f, 1800.0f, 2650.0f, 3500.0f}, // E
  {300.0f, 2050.0f, 2950.0f, 3700.0f}, // I
};
static const float level[5][4] = {
  {1.5f, 0.75f, 0.10f, 0.07f},
  {1.3f, 0.85f, 0.14f, 0.10f},
  {1.0f, 0.90f, 0.32f, 0.24f},
  {1.2f, 0.65f, 0.45f, 0.28f},
  {1.5f, 0.50f, 0.42f, 0.30f},
};
// Filter settings for a vowel (0-1). f0: note, wide: band width, size: moves all formants.
static void formants(float vowel, float f0, float wide, float size, float *a1, float *a2, float *a3, float *g) {
  float x = vowel * 3.9999f;
  int v = (int)x;
  float f = x - (float)v;
  for (int n = 0; n < 4; n++) {
    float fc = formant[v][n] + (formant[v + 1][n] - formant[v][n]) * f;
    fc *= size;
    if (n == 0 && fc < f0) fc = f0; // singers move the first formant up to the note
    fc = clampf(fc, 100.0f, 12000.0f);
    float w = fc * (3.14159265f / SR);
    w *= 1.0f + w * w * 0.33333f; // tan
    float k = (n == 0 ? 0.24f : n == 1 ? 0.17f : 0.12f) * wide; // 1 / Q
    a1[n] = 1.0f / (1.0f + w * (w + k));
    a2[n] = w * a1[n];
    a3[n] = w * a2[n];
    g[n] = k * (level[v][n] + (level[v + 1][n] - level[v][n]) * f);
  }
}

// Four band-pass filters side by side
static inline float voice_filter(float *z, float y, const float *a1, const float *a2, const float *a3, const float *g) {
  float sum = 0.0f;
  for (int n = 0; n < 4; n++) {
    float c1 = z[2 * n], c2 = z[2 * n + 1];
    float v3 = y - c2;
    float v1 = a1[n] * c1 + a2[n] * v3;
    float v2 = c2 + a2[n] * c1 + a3[n] * v3;
    z[2 * n] = 2.0f * v1 - c1;
    z[2 * n + 1] = 2.0f * v2 - c2;
    sum += g[n] * v1;
  }
  return sum;
}

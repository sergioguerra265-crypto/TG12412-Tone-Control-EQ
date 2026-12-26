#pragma once
#include <algorithm>
#include <cmath>
#include <complex>

namespace tg
{
constexpr double pi = 3.14159265358979323846;

// Filtro de 2.º orden (forma directa II transpuesta), estéreo.
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1[2] {}, z2[2] {};

    void set (double B0, double B1, double B2, double A0, double A1, double A2)
    {
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
    double process (double x, int ch)
    {
        const double y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return y;
    }
    double magnitude (double f, double sr) const
    {
        const auto z = std::polar (1.0, -2.0 * pi * f / sr);
        return std::abs ((b0 + b1 * z + b2 * z * z) / (1.0 + a1 * z + a2 * z * z));
    }
    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }

    void peak (double sr, double f, double q, double dB)
    {
        const double A = std::pow (10.0, dB / 40.0), w = 2 * pi * std::min (f, sr * 0.49) / sr;
        const double al = std::sin (w) / (2 * q), c = std::cos (w);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void cut (double sr, double f, double q, bool highPass)
    {
        const double w = 2 * pi * std::min (f, sr * 0.49) / sr, al = std::sin (w) / (2 * q), c = std::cos (w);
        const double k = highPass ? (1 + c) / 2 : (1 - c) / 2;
        set (k, highPass ? -2 * k : 2 * k, k, 1 + al, -2 * c, 1 - al);
    }
    void firstOrder (double sr, double f, bool highPass)
    {
        const double k = std::tan (pi * std::min (f, sr * 0.49) / sr);
        if (highPass) set (1, -1, 0, k + 1, k - 1, 0);
        else          set (k, k, 0, k + 1, k - 1, 0);
    }
};

// Corte de 6/12/18/24 dB por octava (Butterworth). slope: 0..3
struct Cut
{
    Biquad s[2];
    int stages = 0;

    void set (double sr, double f, int slope, bool highPass, bool active)
    {
        const int n = ! active ? 0 : (slope < 2 ? 1 : 2);
        if (slope == 0)      s[0].firstOrder (sr, f, highPass);
        else if (slope == 1) s[0].cut (sr, f, 0.70710678, highPass);
        else if (slope == 2) { s[0].firstOrder (sr, f, highPass); s[1].cut (sr, f, 1.0, highPass); }
        else                 { s[0].cut (sr, f, 0.54119610, highPass); s[1].cut (sr, f, 1.30656296, highPass); }
        for (int i = n; i < 2; ++i) s[i].reset();
        stages = n;
    }
    double process (double x, int ch) { for (int i = 0; i < stages; ++i) x = s[i].process (x, ch); return x; }
    double magnitude (double f, double sr) const
    {
        double m = 1;
        for (int i = 0; i < stages; ++i) m *= s[i].magnitude (f, sr);
        return m;
    }
};

struct Settings
{
    double gain[5] {}, freq[5] { 100, 500, 1000, 5000, 10000 }, q[5] { 0.7, 0.9, 0.9, 0.9, 0.7 };
    double lowCut = 20, highCut = 20000;
    int slope = 3;
    bool analog = true;
};

struct Chain
{
    Biquad band[5];
    Cut hp, lp;

    void update (double sr, const Settings& s)
    {
        for (int i = 0; i < 5; ++i)
        {
            // Analog: Q proporcional (la campana se estrecha al subir la ganancia)
            const double q = s.analog ? s.q[i] * (0.75 + 0.05 * std::abs (s.gain[i])) : s.q[i];
            band[i].peak (sr, s.freq[i], q, s.gain[i]);
        }
        hp.set (sr, s.lowCut, s.slope, true, s.lowCut > 20.5);
        lp.set (sr, s.highCut, s.slope, false, s.highCut < 19900.0);
    }
    double process (double x, int ch)
    {
        x = hp.process (x, ch);
        for (auto& b : band) x = b.process (x, ch);
        return lp.process (x, ch);
    }
    double magnitude (double f, double sr) const
    {
        double m = hp.magnitude (f, sr) * lp.magnitude (f, sr);
        for (auto& b : band) m *= b.magnitude (f, sr);
        return m;
    }
};
}

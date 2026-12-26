#include "../Source/Dsp.h"
#include <cstdio>
int main()
{
    int fails = 0;
    auto db = [] (double m) { return 20 * std::log10 (m); };
    auto check = [&] (const char* n, double got, double want, double tol)
    { const bool ok = std::abs (got - want) <= tol; fails += ! ok; printf ("%s %-22s %.2f dB (esperado %.2f)\n", ok ? "OK " : "MAL", n, got, want); };
    const double sr = 48000;
    tg::Settings s; tg::Chain c; c.update (sr, s);
    check ("plano", db (c.magnitude (1000, sr)), 0, 0.01);
    for (int i = 0; i < 5; ++i) { s = {}; s.gain[i] = 6; c.update (sr, s); check ("banda +6", db (c.magnitude (s.freq[i], sr)), 6, 0.01); }
    for (int sl = 0; sl < 4; ++sl)
    {
        s = {}; s.lowCut = 1000; s.slope = sl; c.update (sr, s);
        check ("corte en fc", db (c.magnitude (1000, sr)), -3.01, 0.05);
        check ("pendiente por octava", db (c.magnitude (62.5, sr)) - db (c.magnitude (31.25, sr)), 6.02 * (sl + 1), 0.2);
    }
    return fails;
}

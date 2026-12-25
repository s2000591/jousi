#pragma once
// DSP snapshot from s2000591/kirjasto 6a3a2d5, KhFilters.h and Classics.h.
// Keep this private namespace independent of any host copy of Kirjasto.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace jousi::detail {
using std::size_t;
constexpr double kPi = 3.14159265358979323846;

template <int NTAPS, int LEN>
class HalfbandOs
{
public:
    static constexpr int N = NTAPS;
    static constexpr int kEven = (N + 1) / 2;
    static constexpr int kHalf = kEven / 2;
    static constexpr int kMask = LEN - 1;

    explicit HalfbandOs(double beta = 7.857)
    {
        const int c = (N - 1) / 2;
        auto i0 = [] (double x) { double sum = 1.0, t = 1.0; for (int k = 1; k < 40; ++k) { t *= (x / (2.0 * k)) * (x / (2.0 * k)); sum += t; } return sum; };
        double h[N]; double sum = 0.0;
        for (int n = 0; n < N; ++n)
        {
            const int t = n - c;
            const double sinc = (t == 0) ? 0.5 : ((t % 2) == 0 ? 0.0 : std::sin(kPi * 0.5 * t) / (kPi * t));
            const double r = (double) t / c;
            h[n] = sinc * i0(beta * std::sqrt(std::max(0.0, 1.0 - r * r))) / i0(beta);
            sum += h[n];
        }
        for (int k = 0; k < kHalf; ++k) e[(size_t) k] = h[2 * k] / sum;
        hc = h[c] / sum;
        reset();
    }

    void reset() { up.fill(0.0); dnB.fill(0.0); dnA.fill(0.0); upPos = dnPos = 0; }

    static constexpr int latency() { return (N - 1) / 2; }

    void upsample(double x, double& a, double& b)
    {
        upPos = (upPos + 1) & kMask;
        up[(size_t) upPos] = x;
        a = 2.0 * fold(up, upPos);
        b = 2.0 * hc * up[(size_t) ((upPos - kDelay) & kMask)];
    }

    double downsample(double a, double b)
    {
        dnPos = (dnPos + 1) & kMask;
        dnA[(size_t) dnPos] = a;
        dnB[(size_t) dnPos] = b;

        return fold(dnA, dnPos) + hc * dnB[(size_t) ((dnPos - kDelay - 1) & kMask)];
    }

private:
    static constexpr int kDelay = ((N - 1) / 2 - 1) / 2;
    std::array<double, kHalf> e{};
    double hc = 0.5;
    std::array<double, LEN> up{}, dnB{}, dnA{};
    int upPos = 0, dnPos = 0;

    double fold(const std::array<double, LEN>& buf, int pos) const
    {
        double acc = 0.0;
        for (int k = 0; k < kHalf; ++k)
            acc += e[(size_t) k] * (buf[(size_t) ((pos - k) & kMask)] + buf[(size_t) ((pos - (kEven - 1) + k) & kMask)]);
        return acc;
    }
};

using Oversampler2x = HalfbandOs<63, 32>;
namespace an {
inline double tanhF (double x)
{
    if (x > 3.0) return 1.0;
    if (x < -3.0) return -1.0;
    const double x2 = x * x;
    return x * (27.0 + x2) / (27.0 + 9.0 * x2);
}
struct Tpt1
{
    double z = 0, G = 0.5;
    void set (double g) { G = g / (1.0 + g); }
    double lp (double x) { const double v = (x - z) * G; const double y = v + z; z = y + v; return y; }
    double hp (double x) { return x - lp (x); }
};

inline double gOf (double fc, double fs) { return std::tan (kPi * std::clamp (fc, 5.0, 0.45 * fs) / fs); }
}
class ZPlane
{
public:
    static constexpr int kSections = 7;
    struct Peak { double f, q, db; };
    struct Frame { Peak p[kSections]; double lp; };
    struct Cube { const char* name; Frame a, b, c {}, d {}; };
    static constexpr int liftMode = 16;
    static constexpr Frame shape (std::array<double, 7> f, double q, std::array<double, 7> gain, double lp)
    {
        Frame r {};
        for (int i = 0; i < kSections; ++i) r.p[i] = { f[i], q, gain[i] };
        r.lp = lp;
        return r;
    }
    static constexpr Frame liftFrame (double y)
    {
        return shape ({90,180,360,720,1440,2880,5760}, 4 + 10*y, {12,12,12,12,12,12,12}, 13000);
    }
    static constexpr int numCubes() { return 30; }
    static const Cube& cube (int i)
    {
        static constexpr Peak F { 1000, 1, 0 };
        static constexpr Cube c[numCubes()] = {
            { "Vokaali A-U", { { { 800, 6, 14 }, { 1150, 7, 10 }, { 2900, 8, 8 }, F, F, F, F }, 6000 },
                             { { { 330, 6, 14 }, { 700, 7, 10 }, { 2550, 8, 6 }, F, F, F, F }, 3500 } },
            { "Faasari", { { { 300, 4, -24 }, { 900, 4, -24 }, { 2700, 4, -24 }, F, F, F, F }, 16000 },
                         { { { 700, 4, -24 }, { 2100, 4, -24 }, { 6300, 4, -24 }, F, F, F, F }, 16000 } },
            { "Kampa-kello", { { { 400, 12, 14 }, { 800, 12, 12 }, { 1200, 12, 10 }, F, F, F, F }, 8000 },
                             { { { 400, 14, 14 }, { 1100, 14, 12 }, { 2650, 14, 10 }, F, F, F, F }, 8000 } },
            { "Puhelin-ilma", { { { 1000, 5, 16 }, { 300, 1, -14 }, { 3200, 1.2, -14 }, F, F, F, F }, 4000 },
                              { { { 120, 0.8, 4 }, { 3000, 0.8, 3 }, { 9000, 0.8, 8 }, F, F, F, F }, 18000 } },
            { "Lihava basso", { { { 80, 2.5, 12 }, { 700, 1, -12 }, { 2500, 2, 6 }, F, F, F, F }, 5000 },
                              { { { 300, 3, 15 }, { 1500, 2, -6 }, { 6000, 2, 10 }, F, F, F, F }, 12000 } },

            { "Vesipisara", { { { 300, 2, 10 }, { 900, 3, 6 }, { 2000, 2, 0 }, { 80, 4, 0 }, { 160, 4, 0 }, { 6000, 6, 0 }, { 10000, 6, 0 } }, 9000 },
                            { { { 320, 5, -18 }, { 2000, 9, 15 }, { 6000, 9, 14 }, { 80, 5, -18 }, { 160, 5, -18 }, { 10000, 9, 12 }, { 4000, 2, -6 } }, 18000 } },
            { "Metallikello", { { { 410, 16, 12 }, { 1130, 16, 11 }, { 1870, 16, 10 }, { 2710, 16, 9 }, { 3950, 16, 8 }, { 5300, 16, 7 }, { 7600, 16, 6 } }, 12000 },
                              { { { 520, 18, 12 }, { 1410, 18, 11 }, { 2600, 18, 10 }, { 3500, 18, 9 }, { 5900, 18, 8 }, { 8100, 18, 7 }, { 11000, 18, 6 } }, 16000 } },
            { "Dissonanssi", { { F, F, F, F, F, F, F }, 18000 },
                             { { { 1000, 12, 12 }, { 1059, 12, 12 }, { 1414, 12, 11 }, { 2120, 12, 10 }, { 2245, 12, 10 }, { 3000, 12, 9 }, { 4240, 12, 8 } }, 14000 } },
            { "Harmoninen kampa", { { { 1000, 10, 12 }, { 2000, 10, 12 }, { 3000, 10, 11 }, { 4000, 10, 11 }, { 5000, 10, 10 }, { 6000, 10, 10 }, { 7000, 10, 9 } }, 12000 },
                                  { { { 1000, 10, 12 }, { 3000, 10, 12 }, { 5000, 10, 11 }, { 7000, 10, 11 }, { 9000, 10, 10 }, { 11000, 10, 10 }, { 13000, 10, 9 } }, 16000 } },
            { "Partatera", { { { 90, 1.5, 6 }, { 700, 1, -15 }, { 2500, 14, 16 }, { 4000, 14, 14 }, { 6500, 14, 12 }, { 300, 2, -4 }, F }, 14000 },
                           { { { 90, 1.5, 4 }, { 400, 1, -15 }, { 1200, 18, 18 }, { 3000, 18, 16 }, { 5000, 18, 14 }, { 8000, 6, 6 }, F }, 16000 } },
            { "Radiokaaos", { { { 1200, 3, 18 }, { 200, 0.7, -24 }, { 5000, 0.7, -24 }, { 2400, 6, 8 }, { 700, 8, 6 }, F, F }, 4500 },
                            { { { 150, 1, 6 }, { 9000, 1.2, 8 }, { 2000, 3, -10 }, { 600, 2, 3 }, { 4500, 4, 5 }, F, F }, 18000 } },

            { "Kissan suu",
              shape ({310,650,990,1450,2200,3200,4600}, 3, {7,4,-9,3,-7,2,-7}, 2300),
              shape ({750,1420,2160,2750,3460,4400,6000}, 4, {9,8,-4,4,6,2,-3}, 8400),
              shape ({240,480,840,1200,1840,2600,3500}, 5, {10,6,-12,7,-6,5,-3}, 3300),
              shape ({900,1850,2600,3300,4200,6100,8300}, 6, {10,9,-7,8,7,5,3}, 12500) },
            { "Nenäontelo",
              shape ({300,550,850,1420,2100,3200,4600}, 2, {2,3,1,1,2,1,1}, 9500),
              shape ({280,510,900,1300,1880,2630,3750}, 5, {11,-18,8,-12,6,-9,5}, 5300),
              shape ({430,820,1100,1950,2470,3470,5400}, 3, {5,6,3,-4,4,2,3}, 12000),
              shape ({440,700,1190,1820,2400,3170,5200}, 8, {12,-22,10,-16,8,-14,5}, 8000) },
            { "Peltipurkki",
              shape ({560,940,1690,2440,3450,5300,7300}, 15, {11,12,10,9,10,7,6}, 13500),
              shape ({95,163,282,455,631,980,1370}, 12, {14,10,12,9,7,5,4}, 3600),
              shape ({480,1080,1520,2900,3900,6250,8800}, 6, {9,7,-9,14,6,-8,8}, 15500),
              shape ({81,185,304,378,820,1260,2170}, 5, {13,8,-11,11,8,-9,6}, 6200) },
            { "Ontto puu",
              shape ({390,721,1130,1900,2800,3800,5100}, 5, {8,9,-5,7,3,-6,2}, 5600),
              shape ({92,205,340,540,730,1150,1770}, 7, {12,10,-8,8,4,-7,3}, 2300),
              shape ({520,970,1350,2150,3130,4350,6120}, 9, {10,11,-7,9,5,-6,5}, 9300),
              shape ({132,285,510,833,1240,1680,2230}, 11, {12,9,-9,10,6,-6,4}, 4700) },
            { "Haamukuoro",
              shape ({310,341,780,843,2180,2880,4100}, 7, {9,7,8,6,-8,6,3}, 4100),
              shape ({690,742,1200,1260,1840,3090,3800}, 8, {10,7,9,6,-7,7,4}, 7000),
              shape ({280,390,1660,1910,2480,3350,5300}, 10, {7,10,6,9,-10,8,4}, 8300),
              shape ({530,810,2280,2500,3050,4130,6500}, 9, {8,10,8,9,-9,8,6}, 11000) },

            { "Spektrihissi", liftFrame (0), liftFrame (0), liftFrame (1), liftFrame (1) },
            { "Särkyvä harmonia",
              shape ({220,440,660,880,1100,1320,1540}, 15, {10,10,10,10,9,9,9}, 5600),
              shape ({220,474,608,997,1021,1490,1960}, 16, {9,11,10,8,7,10,11}, 8500),
              shape ({220,660,1100,1540,1980,2420,2860}, 12, {9,11,10,9,9,9,8}, 7600),
              shape ({185,587,1350,1610,2350,3250,4510}, 18, {9,11,12,8,11,10,9}, 12000) },
            { "Sointupilvi",
              shape ({220,262,330,440,523,659,880}, 19, {10,11,11,9,8,9,8}, 3500),
              shape ({220,277,330,415,554,659,831}, 19, {10,11,11,9,8,9,8}, 4200),
              shape ({220,294,392,587,784,1175,1568}, 19, {10,11,11,9,8,9,8}, 6000),
              shape ({220,330,494,659,988,1319,1976}, 19, {10,11,11,9,8,9,8}, 7000) },
            { "Musta aukko",
              shape ({87,180,355,700,1410,2850,5700}, 5, {8,8,8,8,8,8,8}, 12500),
              shape ({700,700,700,700,700,700,700}, 6, {2,2,2,2,2,2,2}, 2100),
              shape ({160,290,630,1450,3070,5950,11300}, 8, {-9,-9,-9,-9,-9,-9,-9}, 15500),
              shape ({1450,1450,1450,1450,1450,1450,1450}, 4, {-4,-4,-4,-4,-4,-4,-4}, 8500) },
            { "Käänteinen vokaali",
              shape ({800,1150,2900,3600,4550,5900,7600}, 4, {-21,-16,-13,4,-6,3,-3}, 12500),
              shape ({330,700,2550,3250,4200,5100,6400}, 4, {-21,-16,-13,4,-6,3,-3}, 8200),
              shape ({480,1900,2580,3070,3940,5150,7200}, 6, {-22,-18,-16,5,-9,5,-6}, 14500),
              shape ({270,2350,3200,3880,4410,6200,8000}, 6, {-22,-18,-16,5,-9,5,-6}, 15500) },
            { "Ruostuminen",
              shape ({270,540,810,1080,1350,1620,1890}, 6, {7,6,6,5,5,4,4}, 6000),
              shape ({244,637,883,1209,1691,2750,3951}, 14, {9,-15,11,-13,11,-10,9}, 11200),
              shape ({390,780,1170,1560,1950,2340,2730}, 9, {9,7,7,6,6,5,5}, 7700),
              shape ({285,833,1503,2167,3290,5470,8710}, 18, {-17,12,-12,14,-13,12,11}, 16000) },
            { "Unikone",
              shape ({175,336,575,890,1640,2880,4550}, 1.4, {5,-8,7,-9,6,-7,4}, 4200),
              shape ({420,655,1030,1840,2710,4140,7870}, 2.2, {7,-12,8,-10,6,-6,5}, 9800),
              shape ({108,295,430,750,1420,1910,3150}, 3, {-7,8,-10,9,-8,6,-8}, 3100),
              shape ({266,770,1450,2100,3860,5630,9350}, 2, {-10,9,-10,8,-10,7,-6}, 13200) },
            { "Magneettinauha",
              shape ({85,170,380,820,2450,5300,9900}, .85, {2,0,-1,0,1,1,-1}, 15500),
              shape ({115,245,460,980,1750,3700,6900}, .95, {6,-3,2,-2,3,-4,-9}, 3900),
              shape ({130,275,620,1300,3100,5600,8100}, 2, {4,-2,1,-4,4,-5,-6}, 8900),
              shape ({175,330,580,1050,1820,2510,4800}, 2, {6,-7,4,-8,6,-13,-12}, 1950) },
            { "Kaksoiskurkku",
              shape ({340,490,810,1190,2400,2900,3900}, 5, {10,-3,9,-3,6,0,-6}, 5200),
              shape ({750,990,1320,1850,2860,3400,4250}, 5, {10,-3,9,-3,6,0,-6}, 6600),
              shape ({310,760,970,1650,2270,3340,4700}, 9, {12,10,-8,11,8,7,-8}, 6800),
              shape ({880,390,680,1190,3050,2480,4100}, 9, {12,10,-8,11,8,7,-8}, 7200) },
            { "Lasimalja",
              shape ({290,502,817,1340,1910,2630,3800}, 6, {9,-5,9,7,-4,5,4}, 6100),
              shape ({680,1150,1820,3180,4530,6100,8640}, 11, {8,-6,10,9,-5,8,6}, 12600),
              shape ({286,301,795,829,1900,2650,3830}, 19, {9,9,10,9,-7,9,7}, 8200),
              shape ({665,701,1790,1850,4430,6260,8840}, 24, {10,9,11,9,-8,10,9}, 16200) },
            { "Jää",
              shape ({105,211,335,520,1040,2060,4420}, 3, {7,4,-8,6,-9,-5,-6}, 2800),
              shape ({260,590,1120,2150,3800,5960,9120}, 9, {-6,6,-9,10,8,7,5}, 15100),
              shape ({121,184,460,705,1350,3070,5180}, 11, {9,-14,8,-14,10,-11,8}, 5200),
              shape ({420,940,1690,2610,4430,6760,10300}, 19, {-13,10,-16,13,-15,12,10}, 17000) },
            { "Putkiradio",
              shape ({65,125,225,475,940,1700,3600}, .8, {-8,-4,5,1,-3,3,-2}, 6200),
              shape ({95,185,360,660,1250,2200,3450}, .8, {-14,-10,-4,5,7,-4,-8}, 2300),
              shape ({72,140,270,480,810,1380,2640}, 1.4, {-12,-7,8,-6,6,-3,5}, 4200),
              shape ({120,250,450,780,1160,1520,2370}, 1.5, {-16,-13,-7,-4,11,-7,-12}, 1680) },
            { "Aavejouset",
              shape ({110,220,330,440,550,660,880}, 9, {5,9,6,8,5,6,4}, 7600),
              shape ({165,330,495,660,825,990,1320}, 9, {5,9,6,8,5,6,4}, 8700),
              shape ({110,220,330,440,550,660,880}, 15, {-12,11,-12,10,-12,9,9}, 4800),
              shape ({165,330,495,660,825,990,1320}, 15, {-12,11,-12,10,-12,9,9}, 5900) },
            { "Revontulet",
              shape ({185,360,620,1020,1740,3100,5300}, 2, {3,-7,8,-8,7,-6,5}, 9300),
              shape ({490,910,1560,2700,4600,7530,11400}, 3, {3,-7,8,-8,7,-6,5}, 15800),
              shape ({490,910,1560,2700,4600,7530,11400}, 5, {-6,9,-9,10,-9,10,-6}, 16500),
              shape ({185,360,620,1020,1740,3100,5300}, 5, {-6,9,-9,10,-9,10,-6}, 10500) }
        };
        return c[std::clamp (i, 0, numCubes() - 1)];
    }

    void prepare (double sampleRate, uint32_t = 1) { fs = 2.0 * sampleRate; reset(); ctl = 0; }
    void reset() { for (auto& b : bq) b.reset(); lp.z = 0; osU.reset(); osD.reset(); }
    void setCutoff (double hz) { cutoff = hz; }
    void setResonance (double r) { res = std::clamp (r, 0.0, 1.0); }
    void setDrive (double d) { drive = std::clamp (d, 0.0, 1.0); }
    void setY (double y) { axisY = std::clamp (y, 0.0, 1.0); }
    void setMode (int c) { cubeIdx = std::clamp (c, 0, numCubes() - 1); }
    void setMorph (double m) { morph = std::clamp (m, 0.0, 1.0); }
    void setAnalog (double) {}
    static constexpr int latency() { return Oversampler2x::latency(); }

    float process (float x, double fmOct = 0.0)
    {
        if (--ctl <= 0 || fmOct != 0.0) { ctl = 16; update (fmOct); }
        double a, b;
        osU.upsample (x, a, b);
        const double ya = tick (a), yb = tick (b);
        return (float) osD.downsample (ya, yb);
    }

private:
    double tick (double x)
    {
        const double sat = 1.0 + 3.0 * drive;
        double y = x * (1.0 + 2.0 * drive);
        for (int i = 0; i < nActive; ++i)
        {
            y = bq[(size_t) i].tick (y);
            if (drive > 0.0) y = an::tanhF (y * sat * 0.5) / (sat * 0.5);
        }
        y = lp.lp (y);
        return 1.2 * an::tanhF (y / 1.2) / (1.0 + drive);
    }

    Oversampler2x osU, osD;
    struct Bq
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        void reset() { z1 = z2 = 0; }
        double tick (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
        void peak (double f, double q, double db, double fs)
        {
            const double A = std::pow (10.0, db / 40.0), w = 2 * kPi * std::clamp (f, 20.0, 0.45 * fs) / fs, al = std::sin (w) / (2 * q), c = std::cos (w);
            const double a0 = 1 + al / A;
            b0 = (1 + al * A) / a0; b1 = -2 * c / a0; b2 = (1 - al * A) / a0; a1 = -2 * c / a0; a2 = (1 - al / A) / a0;
        }
    };
    std::array<Bq, kSections> bq;
    an::Tpt1 lp;
    double fs = 48000, cutoff = 1000, res = 0.3, drive = 0, morph = 0;
    double axisY = 0;
    int cubeIdx = 0, ctl = 0, nActive = kSections;

    void update (double fmOct)
    {
        const auto& C = cube (cubeIdx);
        const double shift = std::log2 (std::max (20.0, cutoff) / 1000.0) + fmOct;
        const double qMul = 0.5 + 2.5 * res;
        const double dbMul = 0.6 + 0.8 * res;
        const bool xy = C.c.lp > 0;
        auto blend = [&] (double a, double b, double c, double d) {
            const double low = a * (1 - morph) + b * morph;
            return !xy || axisY == 0 ? low : low * (1 - axisY) + (c * (1 - morph) + d * morph) * axisY;
        };
        auto logBlend = [&] (double a, double b, double c, double d) {
            return blend (std::log2 (a), std::log2 (b), xy ? std::log2 (c) : 0, xy ? std::log2 (d) : 0);
        };
        int n = 0;
        for (int i = 0; i < kSections; ++i)
        {
            const auto& A = C.a.p[i]; const auto& B = C.b.p[i];
            const auto& U = C.c.p[i]; const auto& V = C.d.p[i];
            if (A.db == 0 && B.db == 0 && U.db == 0 && V.db == 0) continue;
            double f, db;
            const double q = std::exp2 (logBlend (A.q, B.q, U.q, V.q)) * qMul;
            if (cubeIdx == liftMode)
            {

                double t = (morph == 1 ? 0 : morph) + i / double (kSections);
                t -= std::floor (t);
                const double window = std::sin (kPi * t);
                f = 850 * std::exp2 ((t - .5) * (5 + 2 * axisY) + shift);
                db = A.db * dbMul * window * window;
            }
            else
            {
                f = std::exp2 (logBlend (A.f, B.f, U.f, V.f) + shift);
                db = blend (A.db, B.db, U.db, V.db) * dbMul;
            }

            const double fade = f > 0.4 * fs ? std::max (0.0, 1.0 - (f - 0.4 * fs) / (0.05 * fs)) : 1.0;
            bq[(size_t) n].peak (f, q, db * fade, fs);
            ++n;
        }
        if (n < nActive) for (int i = n; i < nActive; ++i) bq[(size_t) i].reset();
        nActive = n;
        const double lpf = std::exp2 (logBlend (C.a.lp, C.b.lp, C.c.lp, C.d.lp) + shift);
        lp.set (an::gOf (lpf, fs));
    }
};
}

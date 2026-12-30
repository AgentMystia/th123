#include "core/math.h"
#include "core/random.h"

#include <assert.h>
#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void CheckDecimalConversions() {
    char* tail;
    assert(strtol(" -0x2a,7", &tail, 0) == -42 && !strcmp(tail, ",7"));
    assert(atol("  +314.5") == 314);

    // The first positive integer that cannot be represented exactly as a float.
    char decimal[] = "16777217";
    _CRT_DOUBLE wide;
    _CRT_FLOAT narrow;
    assert(_atodbl_l(&wide, decimal, NULL) == 0);
    assert(_atoflt_l(&narrow, decimal, NULL) == 0);
    assert(wide.x == 16777217.0 && narrow.f == 16777216.0f);
    char text[80];
    assert(sprintf_s(text, sizeof(text), "%.0f %.0f", wide.x, narrow.f) > 0);
    assert(!strcmp(text, "16777217 16777216"));

    char fraction[] = "-1.25e-1";
    assert(_atodbl_l(&wide, fraction, NULL) == 0 && wide.x == -0.125);
    assert(sprintf_s(text, sizeof(text), "%.3e %.4f %.5g", wide.x, wide.x, wide.x) > 0);
    assert(!strcmp(text, "-1.250e-001 -0.1250 -0.125"));
    assert(ceil(wide.x) == 0.0 && ceil(-wide.x) == 1.0);
    errno = 0;
    assert(_isnan(sqrt(wide.x)));
    assert(errno == EDOM);
}

static void CheckWideArithmetic() {
    // Read the operands at runtime so VC8 exercises its 64-bit helpers on x86.
    volatile __int64 stride = 4294967297i64;
    volatile __int64 count = -17;
    assert(stride * count == -73014444049i64);
    assert(-73014444054i64 / stride == -17);
    assert(-73014444054i64 / count == 4294967297i64);
    volatile unsigned __int64 maximum = 0xffffffffffffffffui64;
    assert(maximum / static_cast<unsigned __int64>(stride) == 0xffffffffu);
}

static void CheckMagnitude() {
    unsigned original;
    unsigned current;
    assert(_controlfp_s(&original, 0, 0) == 0);
    assert(_controlfp_s(&current, _RC_UP, _MCW_RC) == 0);
    assert((current & _MCW_RC) == _RC_UP);
    assert(_fpclass(fabs(-0.0)) == _FPCLASS_PZ);
    assert(fabs(-DBL_MIN) == DBL_MIN);
    assert(fabs(-DBL_MAX) == DBL_MAX);

    // Each operation selects its own rounding mode and restores the caller's.
    volatile double value = 1.25;
    assert(ceil(value) == 2.0 && ceil(-value) == -1.0);
    assert(floor(value) == 1.0 && floor(-value) == -2.0);
    double integer;
    assert(modf(value, &integer) == 0.25 && integer == 1.0);
    assert(modf(-value, &integer) == -0.25 && integer == -1.0);
    assert(_controlfp_s(&current, 0, 0) == 0 && (current & _MCW_RC) == _RC_UP);
    assert(_controlfp_s(&current, original & _MCW_RC, _MCW_RC) == 0);
    assert((current & _MCW_RC) == (original & _MCW_RC));
}

static void CheckMathEntries() {
    // Call the addressable CRT routines as well as VC8's intrinsic entry points.
    double (__cdecl* volatile power)(double, double) = pow;
    double (__cdecl* volatile remainder)(double, double) = fmod;
    double (__cdecl* volatile logarithm)(double) = log10;
    double (__cdecl* volatile angle)(double) = acos;
    double (__cdecl* volatile direction)(double, double) = atan2;
    double (__cdecl* volatile root)(double) = sqrt;
    volatile double value = -3.5;
    assert(power(value, 3.0) == -42.875);
    assert(power(2.0, -5.0) == 0.03125);
    assert(remainder(value, 2.0) == -1.5);
    assert(remainder(-value, -2.0) == 1.5);
    assert(fabs(logarithm(1000.0) - 3.0) < 1e-14);
    assert(fabs(angle(0.0) - 1.5707963267948966) < 1e-14);
    const double quarter_pi = 0.7853981633974483;
    assert(fabs(direction(-value, -value) - quarter_pi) < 1e-14);
    assert(fabs(direction(-value, value) - 3 * quarter_pi) < 1e-14);
    assert(fabs(direction(value, value) + 3 * quarter_pi) < 1e-14);
    assert(fabs(direction(value, -value) + quarter_pi) < 1e-14);
    assert(root(value * value) == -value);
    assert(static_cast<int>(value) == -3 && static_cast<int>(-value) == 3);
    errno = 0;
    assert(_isnan(angle(2.0)) && errno == EDOM);
}

// Run the last checks on the VC8 x87 paths, including the special entries
// for zero coordinates in the two-argument arctangent table.
static void CheckX87Dispatch() {
    _set_SSE2_enable(0);
    double (__cdecl* volatile exponential)(double) = exp;
    double (__cdecl* volatile logarithm)(double) = log;
    double (__cdecl* volatile direction)(double, double) = atan2;
    const double pi = 3.141592653589793;
    assert(exponential(0.0) == 1.0);
    assert(fabs(exponential(1.0) - 2.718281828459045) < 1e-14);
    assert(fabs(exponential(-2.0) - 0.1353352832366127) < 1e-14);
    assert(logarithm(1.0) == 0.0);
    assert(fabs(logarithm(exponential(3.5)) - 3.5) < 1e-14);
    assert(direction(0.0, 1.0) == 0.0);
    assert(fabs(direction(0.0, -1.0) - pi) < 1e-14);
    assert(fabs(direction(1.0, 0.0) - pi / 2) < 1e-14);
    assert(fabs(direction(-1.0, 0.0) + pi / 2) < 1e-14);
}

static void CheckAngles() {
    assert(Cos(0) == 1.0f && Cos(180) == -1.0f);
    assert(Sin(90) == 1.0f && Sin(270) == -1.0f);
    assert(Sin(-180) == 0.0f && Cos(-90) == 0.0f);
    assert(Tan(90) == 0.0f && Tan(-270.0f) == 0.0f);
    assert(Tan(45) == 1.0f && Tan(-45.0f) == -1.0f);

    for (int degrees = -720; degrees <= 720; ++degrees) {
        assert(Cos(degrees) == Cos(static_cast<float>(degrees)));
        assert(Sin(degrees) == Sin(static_cast<float>(degrees)));
        assert(Tan(degrees) == Tan(static_cast<float>(degrees)));
        assert(Cos(-degrees) == Cos(degrees));
    }

    for (int step = 0; step < 3600; ++step) {
        float degrees = step / 10.0f;
        double radians = step * 3.141592653589793 / 1800.0;
        assert(fabs(Cos(degrees) - cos(radians)) < 1e-7);
        assert(fabs(Sin(degrees) - sin(radians)) < 1e-7);
    }

    // Round the magnitude after the sine phase shift, including half steps.
    assert(Cos(0.049f) == Cos(0));
    assert(Cos(-0.05f) == Cos(0.1f));
    assert(Sin(0.05f) == Sin(0));
    assert(Sin(-0.05f) == Sin(-0.1f));
    assert(Atan2(1.0f, 0.0f) == 90.0f);
    assert(Atan2(-1.0f, 0.0f) == -90.0f);
    assert(Atan2(1.0f, -1.0f) == 135.0f);
    assert(fabs(-1.25f) == 1.25f);
    assert(Square(-9) == 81 && Square(-1.5f) == 2.25f);
}

static void CheckRandom() {
    // Independent std::mt19937 samples at the twist split and across batch boundaries.
    static const int positions[] = {0, 1, 226, 227, 622, 623, 624, 625, 999, 9999};
    static const unsigned int seeds[] = {0, 5489, 123456789, 0xffffffffU};
    static const unsigned int samples[][10] = {
        {2357136044U, 2546248239U, 1277481980U, 3294341718U, 631131020U,
         3791854820U, 341544762U, 1076416385U, 3043451800U, 1543171712U},
        {3499211612U, 581869302U, 3922754098U, 2397746050U, 2227348307U,
         4020325887U, 4178893912U, 610818241U, 1341017984U, 4123659995U},
        {2288500408U, 4254805660U, 1818213800U, 1312179247U, 2537621125U,
         1148743113U, 3380185163U, 1440532628U, 3871123946U, 4147794090U},
        {419326371U, 479346978U, 990247775U, 4246159479U, 1222270187U,
         1027084080U, 3860652269U, 657474326U, 2673539693U, 1117955853U},
    };

    // TrigTable's startup constructor seeds the first stream with zero.
    assert(RandomU32() == samples[0][0]);
    for (int stream = 0; stream < 4; ++stream) {
        SeedRandom(seeds[stream]);
        int next = 0;
        for (int i = 0; i < 10000; ++i) {
            unsigned int value = RandomU32();
            if (next < 10 && i == positions[next]) {
                assert(value == samples[stream][next]);
                ++next;
            }
        }
        assert(next == 10);
    }
    SeedRandom(0);
    assert(RandomRange(100) == 54);
    assert(RandomRange(10) == 5);
    SeedRandom(0);
    assert(RandomRange(0x80000000U) == 2357136044U);
}

int main() {
    CheckRandom();
    CheckAngles();
    CheckMagnitude();
    CheckMathEntries();
    CheckWideArithmetic();
    CheckDecimalConversions();
    CheckX87Dispatch();
    return 0;
}

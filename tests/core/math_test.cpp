#include "core/math.h"
#include "core/random.h"

#include <assert.h>
#include <float.h>
#include <math.h>

static void CheckMagnitude() {
    unsigned original;
    unsigned current;
    assert(_controlfp_s(&original, 0, 0) == 0);
    assert(_controlfp_s(&current, _RC_UP, _MCW_RC) == 0);
    assert((current & _MCW_RC) == _RC_UP);
    assert(_fpclass(fabs(-0.0)) == _FPCLASS_PZ);
    assert(fabs(-DBL_MIN) == DBL_MIN);
    assert(fabs(-DBL_MAX) == DBL_MAX);
    assert(_controlfp_s(&current, original & _MCW_RC, _MCW_RC) == 0);
    assert((current & _MCW_RC) == (original & _MCW_RC));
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
    return 0;
}

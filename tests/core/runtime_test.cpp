#include "core/character_name.h"

#include <assert.h>
#include <math.h>
#include <mbstring.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wchar.h>

typedef int (__cdecl* Initializer)();
extern "C" int __cdecl _initterm_e(Initializer* first, Initializer* last);
extern "C" char* __cdecl _wincmdln();
extern "C" char* _acmdln;
extern "C" void __cdecl _fpmath(int);
extern "C" void __cdecl _fpclear();
extern "C" void (__cdecl *const _FPinit)(int);
extern "C" void (__cdecl *const _FPmtinit)();
extern "C" void (__cdecl *const _FPmtterm)();

static int initialized;
static int depth;

// Startup runs the two dynamic initializers in definition order. The nested
// object checks destruction through a C++ exception before normal exit.
struct Lifetime {
    explicit Lifetime(int order) : position(order) {
        ++depth;
        assert(depth == position);
    }

    ~Lifetime() {
        assert(depth == position);
        --depth;
    }

    int position;
};

static Lifetime first(1);
static Lifetime second(2);

static int exitCalls;
static const int callbackCount = 40;

static void __cdecl CountExitCall() {
    ++exitCalls;
}

static void __cdecl BeforeGlobalDestruction() {
    assert(depth == 2 && exitCalls == callbackCount);
}

static int __cdecl ContinueInitialization() {
    ++initialized;
    return 0;
}

static int __cdecl StopInitialization() {
    return 7;
}

static void TestStartup() {
    assert(depth == 2);
    assert(atexit(BeforeGlobalDestruction) == 0);
    // The VC8 exit table initially holds 32 pointers. Earlier registrations
    // must survive growth and run after all callbacks added below.
    for (int i = 0; i < callbackCount; ++i)
        assert(atexit(CountExitCall) == 0);
    assert(_FPinit == _fpmath);
    assert(_FPmtinit == _fpclear && _FPmtterm == _fpclear);
    try {
        Lifetime nested(3);
        throw 27;
    } catch (int code) {
        assert(code == 27 && depth == 2);
    }

    Initializer group[] = {ContinueInitialization, NULL, StopInitialization, ContinueInitialization};
    assert(_initterm_e(group, group + 2) == 0 && initialized == 1);
    assert(_initterm_e(group, group + 4) == 7 && initialized == 2);

    char quoted[] = "\"test directory\\program.exe\"  \t --index 7";
    char plain[] = "program.exe";
    char* saved = _acmdln;
    _acmdln = quoted;
    assert(!strcmp(_wincmdln(), "--index 7"));
    _acmdln = plain;
    assert(_wincmdln() == plain + sizeof(plain) - 1);
    _acmdln = saved;
}

static int __cdecl CompareIntegers(const void* left, const void* right) {
    int a = *static_cast<const int*>(left);
    int b = *static_cast<const int*>(right);
    return (a > b) - (a < b);
}

static void TestNonlocalReturn() {
    jmp_buf target;
    switch (setjmp(target)) {
    case 0:
        longjmp(target, 17);
    case 17:
        break;
    default:
        assert(false);
    }
    // The C library reports a requested zero return as one.
    switch (setjmp(target)) {
    case 0:
        longjmp(target, 0);
    case 1:
        break;
    default:
        assert(false);
    }
}

static void TestArrayAllocation() {
    const unsigned count = 513;
    unsigned* data = new unsigned[count];
    for (unsigned i = 0; i < count; ++i)
        data[i] = i + 2;
    assert(data[0] == 2 && data[256] == 258 && data[count - 1] == count + 1);
    delete[] data;
}

static void TestSortingAndGrowth() {
    const int source[] = {3, 7, -1, 4, 4, 3, 0, -2, 10, 7, 6, 1};
    const int sorted[] = {-2, -1, 0, 1, 3, 3, 4, 4, 6, 7, 7, 10};
    int* data = static_cast<int*>(calloc(12, sizeof(int)));
    assert(data && !data[0] && !data[11]);
    memcpy(data, source, sizeof(source));
    qsort(data, 12, sizeof(int), CompareIntegers);
    assert(!memcmp(data, sorted, sizeof(sorted)));
    data = static_cast<int*>(_recalloc(data, 512, sizeof(int)));
    assert(data && !memcmp(data, sorted, sizeof(sorted)) && !data[511]);
    free(data);
}

static void TestFields() {
    g_CharacterNames[7] = "Guest";
    char* row = _strdup("guest,42,-0.5");
    assert(row && strcspn(row, ",;") == 5 && strpbrk(row, ",;") == row + 5);
    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(row);
    assert(_mbschr(bytes, ',') == bytes + 5 && _mbsrchr(bytes, ',') == bytes + 8);
    char* next = NULL;
    assert(FindCharacterId(strtok_s(row, ",", &next)) == 7);
    assert(atoi(strtok_s(NULL, ",", &next)) == 42);
    double value = atof(strtok_s(NULL, ",", &next));
    assert(value == -0.5 && !strtok_s(NULL, ",", &next));
    int exponent;
    assert(frexp(value, &exponent) == -0.5 && exponent == 0);
    assert(ldexp(value, 3) == -4.0 && _copysign(value, 1.0) == 0.5);
    free(row);
}

static int Format(wchar_t* output, size_t capacity, const wchar_t* format, ...) {
    va_list args;
    va_start(args, format);
    int count = _vswprintf_c_l(output, capacity, format, NULL, args);
    va_end(args);
    return count;
}

static void TestNarrowFormatting() {
    assert(_get_printf_count_output() == 0);
    char output[32];
    assert(sprintf_s(output, sizeof(output), "%#06x/%*.*s/%+05d", 42, 5, 3, "abcdef", 7) == 18);
    assert(!strcmp(output, "0x002a/  abc/+0007"));
    output[5] = '#';
    assert(sprintf_s(output, 5, "%ls", L"text") == 4);
    assert(!strcmp(output, "text") && output[5] == '#');
    assert(_snprintf_s(output, 5, _TRUNCATE, "%s", "longer") == -1);
    assert(!strcmp(output, "long") && output[5] == '#');
}

static void TestWideFormatting() {
    wchar_t output[32];
    assert(Format(output, 32, L"%S", "127.0.0.1") == 9);
    assert(!wcscmp(output, L"127.0.0.1"));
    assert(Format(output, 32, L"%03d %-4.2ls!", 7, L"abc") == 9);
    assert(!wcscmp(output, L"007 ab  !"));
    output[5] = L'#';
    assert(Format(output, 5, L"%ls", L"text") == 4);
    assert(!wcscmp(output, L"text") && output[5] == L'#');
    assert(Format(output, 5, L"%ls", L"longer") == -1);
    assert(output[4] == L'\0' && output[5] == L'#');
}

static void TestEnvironment() {
    // Use a process-local test variable and exercise both CRT string encodings.
    const char* name = "TH123_RUNTIME_TEST_FIELD";
    const wchar_t* wide_name = L"TH123_RUNTIME_TEST_FIELD";
    char value[16];
    wchar_t wide_value[16];
    size_t size;
    assert(_putenv_s(name, "1 2") == 0);
    assert(_wgetenv_s(&size, wide_value, 16, wide_name) == 0);
    assert(size == 4 && !wcscmp(wide_value, L"1 2"));
    assert(_wputenv_s(wide_name, L"a=b") == 0);
    assert(getenv_s(&size, value, 16, "th123_runtime_test_field") == 0);
    assert(size == 4 && !strcmp(value, "a=b"));
    assert(_putenv_s(name, "") == 0);
    assert(getenv_s(&size, value, 16, name) == 0 && size == 0);
    assert(_wgetenv_s(&size, wide_value, 16, wide_name) == 0 && size == 0);
}

static void TestDaylightSavingTime() {
    assert(_putenv("TZ=PST8PDT") == 0);
    _tzset();
    long offset, adjustment;
    int enabled;
    assert(_get_timezone(&offset) == 0 && offset == 8 * 3600);
    assert(_get_daylight(&enabled) == 0 && enabled != 0);
    assert(_get_dstbias(&adjustment) == 0 && adjustment == -3600);
    size_t length;
    char name[8];
    assert(_get_tzname(&length, name, sizeof(name), 0) == 0);
    assert(length == 4 && !strcmp(name, "PST"));
    assert(_get_tzname(&length, name, sizeof(name), 1) == 0);
    assert(length == 4 && !strcmp(name, "PDT"));
    // 15:00 UTC on January 1 and July 1, 2008.
    const __time64_t winter = 1199199600;
    const __time64_t summer = 1214924400;
    struct tm local;
    assert(_localtime64_s(&local, &winter) == 0);
    assert(local.tm_hour == 7 && local.tm_isdst == 0);
    assert(_localtime64_s(&local, &summer) == 0);
    assert(local.tm_hour == 8 && local.tm_isdst == 1);
}

static void TestLeapDay() {
    // Pin the zone in this test process so UTC and local time agree.
    assert(_putenv("TZ=UTC0") == 0);
    _tzset();
    const __time64_t leap_day = 951827696;
    struct tm utc, local;
    assert(_gmtime64_s(&utc, &leap_day) == 0);
    assert(utc.tm_year == 100 && utc.tm_mon == 1 && utc.tm_mday == 29);
    assert(utc.tm_hour == 12 && utc.tm_min == 34 && utc.tm_sec == 56);
    assert(utc.tm_yday == 59 && utc.tm_wday == 2);
    assert(_localtime64_s(&local, &leap_day) == 0);
    assert(local.tm_yday == utc.tm_yday && local.tm_hour == utc.tm_hour);
}

int main(int argc, char** argv) {
    assert(argc > 0 && argc == __argc && argv == __argv);
    assert(argv[0][0] && argv[argc] == NULL);
    TestStartup();
    TestEnvironment();
    TestNonlocalReturn();
    TestArrayAllocation();
    TestSortingAndGrowth();
    TestFields();
    TestNarrowFormatting();
    TestWideFormatting();
    TestDaylightSavingTime();
    TestLeapDay();
    return 0;
}

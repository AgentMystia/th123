/* Present a fixed wall-clock reading to processes that ask glibc for it.
 *
 * Wine's ntdll reads the wall clock through glibc (the time_t-64 variants on
 * i386, for example __clock_gettime64), and LINK stores that reading in the
 * PE TimeDateStamp and in the debug directory.  Only CLOCK_REALTIME and
 * CLOCK_REALTIME_COARSE are replaced; monotonic and CPU clocks keep running,
 * so waits and timeouts are unaffected.  wineserver is never faked: it
 * compares the deadlines its clients derive from their own clock with its own
 * clock, and a frozen server clock stalls every timed wait.
 *
 * TH123_FAKE_TIME holds the number of seconds since 1970 in any strtol base.
 * Without it the library is inert.  Build one copy per architecture into the
 * multiarch library directories so LD_PRELOAD=libth123faketime.so resolves
 * for every ELF class without loader warnings.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

/* glibc's 64-bit-time structures on 32-bit targets. */
struct th123_timespec64 {
    long long tv_sec;
    long long tv_nsec;
};

struct th123_timeval64 {
    long long tv_sec;
    long long tv_usec;
};

typedef int (*clock_gettime_fn)(clockid_t, struct timespec *);
typedef int (*clock_gettime64_fn)(clockid_t, struct th123_timespec64 *);
typedef int (*gettimeofday_fn)(struct timeval *, void *);
typedef int (*gettimeofday64_fn)(struct th123_timeval64 *, void *);
typedef time_t (*time_fn)(time_t *);
typedef long long (*time64_fn)(long long *);

static clock_gettime_fn real_clock_gettime;
static clock_gettime64_fn real_clock_gettime64;
static gettimeofday_fn real_gettimeofday;
static gettimeofday64_fn real_gettimeofday64;
static time_fn real_time;
static time64_fn real_time64;

static long long fake_seconds;
static int enabled;

static int excluded_process(void)
{
    char exe[PATH_MAX + 1];
    ssize_t size = readlink("/proc/self/exe", exe, PATH_MAX);
    const char *base;
    if (size <= 0)
        return 0;
    exe[size] = 0;
    base = strrchr(exe, '/');
    base = base ? base + 1 : exe;
    return strncmp(base, "wineserver", 10) == 0;
}

static void initialize(void) __attribute__((constructor));
static void initialize(void)
{
    const char *value = getenv("TH123_FAKE_TIME");
    const char *debug = getenv("TH123_FAKE_TIME_DEBUG");
    int excluded = excluded_process();
    char *end;
    long long seconds;
    if (debug && *debug) {
        char line[128];
        int length = snprintf(line, sizeof line, "th123-fake-time: TH123_FAKE_TIME=%s%s\n",
                              value ? value : "(unset)", excluded ? " (wineserver, inert)" : "");
        if (length > 0)
            write(2, line, length);
    }
    if (!value || !*value || excluded)
        return;
    seconds = strtoll(value, &end, 0);
    if (*end)
        return;
    fake_seconds = seconds;
    enabled = 1;
}

static int is_wall_clock(clockid_t clock)
{
    if (clock == CLOCK_REALTIME)
        return 1;
#ifdef CLOCK_REALTIME_COARSE
    if (clock == CLOCK_REALTIME_COARSE)
        return 1;
#endif
#ifdef CLOCK_REALTIME_ALARM
    if (clock == CLOCK_REALTIME_ALARM)
        return 1;
#endif
    return 0;
}

/* Resolve the next definition once; fail like a missing system call.  The
 * time_t-64 entry points are new in glibc 2.34 and are also looked up with
 * their version, because some glibc builds do not expose them unversioned. */
#define RESOLVE(name) \
    do { \
        if (!real_##name) { \
            real_##name = (typeof(real_##name))dlsym(RTLD_NEXT, #name); \
            if (!real_##name) \
                real_##name = (typeof(real_##name))dlvsym(RTLD_NEXT, #name, "GLIBC_2.34"); \
            if (!real_##name) { \
                errno = ENOSYS; \
                return -1; \
            } \
        } \
    } while (0)

int clock_gettime(clockid_t clock, struct timespec *ts)
{
    if (enabled && is_wall_clock(clock)) {
        ts->tv_sec = (time_t)fake_seconds;
        ts->tv_nsec = 0;
        return 0;
    }
    RESOLVE(clock_gettime);
    return real_clock_gettime(clock, ts);
}

int gettimeofday(struct timeval *tv, void *zone)
{
    if (enabled) {
        tv->tv_sec = (time_t)fake_seconds;
        tv->tv_usec = 0;
        return 0;
    }
    RESOLVE(gettimeofday);
    return real_gettimeofday(tv, zone);
}

time_t time(time_t *result)
{
    if (enabled) {
        if (result)
            *result = (time_t)fake_seconds;
        return (time_t)fake_seconds;
    }
    RESOLVE(time);
    return real_time(result);
}

#ifdef __i386__
int __clock_gettime64(clockid_t clock, struct th123_timespec64 *ts)
{
    if (enabled && is_wall_clock(clock)) {
        ts->tv_sec = fake_seconds;
        ts->tv_nsec = 0;
        return 0;
    }
    RESOLVE(clock_gettime64);
    return real_clock_gettime64(clock, ts);
}

int __gettimeofday64(struct th123_timeval64 *tv, void *zone)
{
    if (enabled) {
        tv->tv_sec = fake_seconds;
        tv->tv_usec = 0;
        return 0;
    }
    RESOLVE(gettimeofday64);
    return real_gettimeofday64(tv, zone);
}

long long __time64(long long *result)
{
    if (enabled) {
        if (result)
            *result = fake_seconds;
        return fake_seconds;
    }
    RESOLVE(time64);
    return real_time64(result);
}
#endif

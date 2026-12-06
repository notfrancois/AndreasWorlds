#include <cstdint>
#include <cstdio>
#include <functional>
#include <utility>
#include <vector>

#include "CSkinThrottle.h"

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(expr) Check((expr), #expr, __FILE__, __LINE__)

static void Check(bool ok, const char* expr, const char* file, int line)
{
    g_checks++;
    if (!ok)
    {
        g_failures++;
        std::printf("FAIL %s:%d: %s\n", file, line, expr);
    }
}

static void TestFirstChangeRelaysAtOnce()
{
    CSkinThrottle throttle{};
    uint16_t model = 0;

    throttle.Submit(7);
    CHECK(throttle.Take(5000, model));
    CHECK(model == 7);
    CHECK(throttle.Visible() == 7);
    CHECK(!throttle.Take(9000, model));
}

static void TestBurstRelaysOnlyTheLatest()
{
    CSkinThrottle throttle{};
    uint16_t model = 0;

    throttle.Submit(7);
    CHECK(throttle.Take(5000, model));

    for (uint16_t next = 9; next < 60; next++)
    {
        throttle.Submit(next);
        CHECK(!throttle.Take(5000 + next, model));
    }
    CHECK(throttle.Visible() == 7);

    CHECK(throttle.Take(5000 + CSkinThrottle::INTERVAL_MS, model));
    CHECK(model == 59);
}

static void TestReturnToVisibleSendsNothing()
{
    CSkinThrottle throttle{};
    uint16_t model = 0;

    throttle.Submit(SkinId::CJ);
    CHECK(!throttle.Take(1000, model));

    throttle.Submit(7);
    CHECK(throttle.Take(1000, model));
    throttle.Submit(9);
    throttle.Submit(7);
    CHECK(!throttle.Take(9000, model));
    CHECK(throttle.Visible() == 7);
}

static void TestServerTimeWraps()
{
    CSkinThrottle throttle{};
    uint16_t model = 0;

    throttle.Submit(7);
    CHECK(throttle.Take(0xFFFFFF00u, model));
    throttle.Submit(9);
    CHECK(!throttle.Take(0x00000100u, model));
    CHECK(throttle.Take(0x00000300u, model));
    CHECK(model == 9);
}

int main()
{
    const std::vector<std::pair<const char*, std::function<void()>>> tests = {
        {"first change relays at once", TestFirstChangeRelaysAtOnce},
        {"burst relays only the latest", TestBurstRelaysOnlyTheLatest},
        {"return to visible sends nothing", TestReturnToVisibleSendsNothing},
        {"server time wraps", TestServerTimeWraps},
    };

    for (const auto& [name, test] : tests)
    {
        const int before = g_failures;
        test();
        std::printf("%s %s\n", g_failures == before ? "ok  " : "FAIL", name);
    }

    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}

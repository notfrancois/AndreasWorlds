#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "packet_stub.h"
#include "network/packets/access.h"
#include "join_password.h"
#include "Access/CJoinGuard.h"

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

static int g_peerTokens[16];

static const void* Peer(int index)
{
    return &g_peerTokens[index];
}

static void Fill(const std::string& value, JoinPassword::Buffer& buffer)
{
    JoinPassword::Copy(value, buffer);
}

static eJoinVerdict Try(CJoinGuard& guard, int peer, uint32_t source, const std::string& password, uint32_t now)
{
    JoinPassword::Buffer attempt{};
    Fill(password, attempt);
    return guard.Submit(Peer(peer), source, attempt, now);
}

static void TestRule()
{
    CHECK(JoinPassword::IsValid("grove-st_92!"));
    CHECK(JoinPassword::IsValid(std::string(JoinPassword::MAX_LENGTH, 'x')));
    CHECK(!JoinPassword::IsValid(""));
    CHECK(!JoinPassword::IsValid(std::string(JoinPassword::MAX_LENGTH + 1, 'x')));
    CHECK(!JoinPassword::IsValid("big smoke"));
    CHECK(!JoinPassword::IsValid("tab\there"));
    CHECK(!JoinPassword::IsValid("contrase\xC3\xB1"));
    CHECK(!JoinPassword::IsValid(std::string("a\x7F")));
}

static void TestBuffers()
{
    JoinPassword::Buffer expected{};
    JoinPassword::Buffer attempt{};
    Fill("ballas", expected);
    Fill("ballas", attempt);
    CHECK(JoinPassword::Matches(expected, attempt));

    Fill("balla", attempt);
    CHECK(!JoinPassword::Matches(expected, attempt));
    Fill("ballas2", attempt);
    CHECK(!JoinPassword::Matches(expected, attempt));

    JoinPassword::Buffer hostile;
    std::memset(hostile, 'Z', sizeof(hostile));
    std::memcpy(hostile, "ballas", 7);
    JoinPassword::Normalize(hostile);
    CHECK(JoinPassword::Matches(expected, hostile));

    std::memset(hostile, 'Z', sizeof(hostile));
    JoinPassword::Normalize(hostile);
    CHECK(hostile[JoinPassword::MAX_LENGTH] == '\0');
    CHECK(std::strlen(hostile) == JoinPassword::MAX_LENGTH);
}

static void TestPacket()
{
    JoinPasswordPacket in{};
    Fill("vagos", in.password);
    in.password[10] = 'Q';

    uint8_t buffer[256]{};
    serialize::WriteStream writer(buffer, sizeof(buffer));
    CHECK(in.SerializeWrite(writer));
    writer.Flush();

    JoinPasswordPacket out{};
    serialize::ReadStream reader(buffer, writer.GetBytesProcessed());
    CHECK(out.SerializeRead(reader));
    CHECK(std::string(out.password) == "vagos");
    CHECK(out.password[10] == '\0');

    uint8_t truncated[4]{};
    JoinPasswordPacket shortOut{};
    serialize::ReadStream shortReader(truncated, sizeof(truncated));
    CHECK(!shortOut.SerializeRead(shortReader));
}

static void TestOpenServer()
{
    CJoinGuard guard;
    CHECK(guard.Configure(""));
    CHECK(!guard.IsRequired());
    CHECK(guard.IsAdmitted(Peer(0)));
    CHECK(Try(guard, 0, 1, "anything", 0) == eJoinVerdict::ADMITTED);

    CHECK(!guard.Configure("has space"));
    CHECK(!guard.IsRequired());
    CHECK(guard.IsAdmitted(Peer(0)));
}

static void TestAdmission()
{
    CJoinGuard guard;
    CHECK(guard.Configure("grove4life"));
    CHECK(guard.IsRequired());
    CHECK(!guard.IsAdmitted(Peer(1)));

    CHECK(Try(guard, 1, 10, "grove4lif", 0) == eJoinVerdict::WRONG_PASSWORD);
    CHECK(!guard.IsAdmitted(Peer(1)));
    CHECK(Try(guard, 1, 10, "grove4life", 0) == eJoinVerdict::ADMITTED);
    CHECK(guard.IsAdmitted(Peer(1)));
    CHECK(!guard.IsAdmitted(Peer(2)));

    guard.Forget(Peer(1));
    CHECK(!guard.IsAdmitted(Peer(1)));

    CHECK(guard.Configure("grove4life"));
    CHECK(!guard.IsAdmitted(Peer(1)));
}

static void TestThrottle()
{
    CJoinGuard guard;
    CHECK(guard.Configure("grove4life"));

    for (uint32_t i = 0; i < CJoinGuard::MAX_FAILURES; i++)
    {
        CHECK(Try(guard, 3, 20, "guess", 1000 + i) == eJoinVerdict::WRONG_PASSWORD);
    }
    CHECK(Try(guard, 3, 20, "grove4life", 2000) == eJoinVerdict::THROTTLED);
    CHECK(!guard.IsAdmitted(Peer(3)));
    CHECK(Try(guard, 4, 21, "grove4life", 2000) == eJoinVerdict::ADMITTED);

    CHECK(Try(guard, 3, 20, "grove4life", 1000 + CJoinGuard::LOCKOUT_MS - 1) == eJoinVerdict::THROTTLED);
    CHECK(Try(guard, 3, 20, "grove4life", 1000 + CJoinGuard::LOCKOUT_MS) == eJoinVerdict::ADMITTED);

    for (uint32_t i = 0; i + 1 < CJoinGuard::MAX_FAILURES; i++)
    {
        CHECK(Try(guard, 5, 30, "guess", 0) == eJoinVerdict::WRONG_PASSWORD);
    }
    CHECK(Try(guard, 5, 30, "grove4life", 0) == eJoinVerdict::ADMITTED);
    CHECK(Try(guard, 5, 30, "guess", 0) == eJoinVerdict::WRONG_PASSWORD);
    CHECK(guard.TrackedSources() == 1);
}

static void TestClockWrap()
{
    CJoinGuard guard;
    CHECK(guard.Configure("grove4life"));
    const uint32_t start = 0xFFFFFFFFu - 10;
    for (uint32_t i = 0; i < CJoinGuard::MAX_FAILURES; i++)
    {
        CHECK(Try(guard, 6, 40, "guess", start) == eJoinVerdict::WRONG_PASSWORD);
    }
    CHECK(Try(guard, 6, 40, "grove4life", 20) == eJoinVerdict::THROTTLED);
    CHECK(Try(guard, 6, 40, "grove4life", CJoinGuard::LOCKOUT_MS) == eJoinVerdict::ADMITTED);
}

static void TestTrackedSourcesStayBounded()
{
    CJoinGuard guard;
    CHECK(guard.Configure("grove4life"));
    for (uint32_t source = 0; source < CJoinGuard::MAX_TRACKED_SOURCES; source++)
    {
        for (uint32_t i = 0; i < CJoinGuard::MAX_FAILURES; i++)
        {
            Try(guard, 7, 1000 + source, "guess", source);
        }
    }
    CHECK(guard.TrackedSources() == CJoinGuard::MAX_TRACKED_SOURCES);
    CHECK(Try(guard, 7, 1000, "grove4life", 500) == eJoinVerdict::THROTTLED);

    CHECK(Try(guard, 8, 5000, "guess", 600) == eJoinVerdict::WRONG_PASSWORD);
    CHECK(guard.TrackedSources() == CJoinGuard::MAX_TRACKED_SOURCES);
    CHECK(Try(guard, 7, 1000, "grove4life", 700) == eJoinVerdict::ADMITTED);
    CHECK(Try(guard, 7, 1001, "grove4life", 700) == eJoinVerdict::THROTTLED);

    CHECK(Try(guard, 9, 6000, "guess", 1000 + CJoinGuard::LOCKOUT_MS) == eJoinVerdict::WRONG_PASSWORD);
    CHECK(guard.TrackedSources() < CJoinGuard::MAX_TRACKED_SOURCES);
}

int main()
{
    const std::vector<std::pair<const char*, std::function<void()>>> tests = {
        {"password rule", TestRule},
        {"buffers", TestBuffers},
        {"packet", TestPacket},
        {"open server", TestOpenServer},
        {"admission", TestAdmission},
        {"throttle", TestThrottle},
        {"clock wrap", TestClockWrap},
        {"tracked sources", TestTrackedSourcesStayBounded},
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

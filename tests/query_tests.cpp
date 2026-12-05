#include <cstdio>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "server_query.h"

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(expr) Check((expr), #expr, __LINE__)

static void Check(bool ok, const char* expr, int line)
{
    g_checks++;
    if (!ok)
    {
        g_failures++;
        std::printf("  failed line %d: %s\n", line, expr);
    }
}

static const char kGoldenResponseHex[] =
    "434f4f50414e4452efbeadde04030201030800012a000000002733690000000002434a0764656661756c7405536d6f6b65";

static std::vector<uint8_t> FromHex(const char* hex)
{
    std::vector<uint8_t> out;
    for (size_t i = 0; hex[i] != '\0' && hex[i + 1] != '\0'; i += 2)
    {
        out.push_back(static_cast<uint8_t>(std::stoul(std::string(hex + i, 2), nullptr, 16)));
    }
    return out;
}

static ServerQueryInfo GoldenInfo()
{
    ServerQueryInfo info{};
    info.version = 0x01020304;
    info.players = 3;
    info.maxPlayers = 8;
    info.worldStatus = 0;
    info.autosave = true;
    info.revision = 42;
    info.savedAt = 1764960000;
    info.hostName = "CJ";
    info.worldName = "default";
    info.savedBy = "Smoke";
    return info;
}

static void TestRequest()
{
    uint8_t request[ServerQuery::REQUEST_SIZE];
    CHECK(ServerQuery::WriteRequest(0xA1B2C3D4, request) == ServerQuery::REQUEST_SIZE);

    uint32_t nonce = 0;
    CHECK(ServerQuery::ReadRequest(request, sizeof(request), nonce));
    CHECK(nonce == 0xA1B2C3D4);
    CHECK(!ServerQuery::ReadRequest(request, sizeof(request) - 1, nonce));
    CHECK(!ServerQuery::ReadRequest(nullptr, sizeof(request), nonce));

    request[0] = 'X';
    CHECK(!ServerQuery::ReadRequest(request, sizeof(request), nonce));
}

static void TestGoldenResponse()
{
    uint8_t buffer[ServerQuery::MAX_RESPONSE_SIZE];
    const size_t size = ServerQuery::WriteResponse(0xDEADBEEF, GoldenInfo(), buffer);
    const std::vector<uint8_t> golden = FromHex(kGoldenResponseHex);
    CHECK(std::vector<uint8_t>(buffer, buffer + size) == golden);

    uint32_t nonce = 0;
    ServerQueryInfo info{};
    CHECK(ServerQuery::ReadResponse(golden.data(), golden.size(), nonce, info));
    CHECK(nonce == 0xDEADBEEF);
    CHECK(info.version == 0x01020304);
    CHECK(info.players == 3 && info.maxPlayers == 8 && info.autosave);
    CHECK(!info.password);
    CHECK(info.revision == 42 && info.savedAt == 1764960000);
    CHECK(info.hostName == "CJ" && info.worldName == "default" && info.savedBy == "Smoke");
}

static void TestPasswordFlag()
{
    ServerQueryInfo info = GoldenInfo();
    info.password = true;
    uint8_t buffer[ServerQuery::MAX_RESPONSE_SIZE];
    const size_t size = ServerQuery::WriteResponse(7, info, buffer);
    CHECK(buffer[ServerQuery::MAGIC_SIZE + 11] == (ServerQuery::FLAG_AUTOSAVE | ServerQuery::FLAG_PASSWORD));

    uint32_t nonce = 0;
    ServerQueryInfo out{};
    CHECK(ServerQuery::ReadResponse(buffer, size, nonce, out));
    CHECK(out.password && out.autosave);
}

static void TestHostileResponses()
{
    const std::vector<uint8_t> golden = FromHex(kGoldenResponseHex);
    uint32_t nonce = 0;
    ServerQueryInfo info{};

    CHECK(!ServerQuery::ReadResponse(golden.data(), golden.size() - 1, nonce, info));

    std::vector<uint8_t> longText = golden;
    longText[ServerQuery::FIXED_RESPONSE_SIZE] = 200;
    CHECK(!ServerQuery::ReadResponse(longText.data(), longText.size(), nonce, info));

    std::vector<uint8_t> trailing = golden;
    trailing.push_back(0);
    CHECK(!ServerQuery::ReadResponse(trailing.data(), trailing.size(), nonce, info));

    std::vector<uint8_t> magic = golden;
    magic[7] = 'Q';
    CHECK(!ServerQuery::ReadResponse(magic.data(), magic.size(), nonce, info));
}

static void TestLimits()
{
    ServerQueryInfo info = GoldenInfo();
    info.hostName = std::string(100, 'h');
    info.worldName = std::string(100, 'w');
    info.savedBy = std::string(100, 's');

    uint8_t buffer[ServerQuery::MAX_RESPONSE_SIZE];
    const size_t size = ServerQuery::WriteResponse(1, info, buffer);
    CHECK(size == ServerQuery::MAX_RESPONSE_SIZE);
    CHECK(size <= ServerQuery::REQUEST_SIZE * 3);

    uint32_t nonce = 0;
    ServerQueryInfo parsed{};
    CHECK(ServerQuery::ReadResponse(buffer, size, nonce, parsed));
    CHECK(parsed.hostName.size() == ServerQuery::MAX_TEXT);
}

int main()
{
    const std::vector<std::pair<const char*, std::function<void()>>> tests = {
        {"request", TestRequest},
        {"golden response", TestGoldenResponse},
        {"password flag", TestPasswordFlag},
        {"hostile responses", TestHostileResponses},
        {"limits", TestLimits},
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

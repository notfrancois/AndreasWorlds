#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <functional>
#include <utility>
#include <vector>

#include "network/skin_id.h"
#include "network/wide_text.h"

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

static constexpr int TEXT_BUFFER = 8;

struct WideTextMessage
{
    wchar_t text[TEXT_BUFFER]{};

    template <typename Stream>
    bool Serialize(Stream& stream)
    {
        return WideText::Serialize(stream, text, TEXT_BUFFER);
    }
};

struct SkinMessage
{
    uint16_t model = SkinId::CJ;

    template <typename Stream>
    bool Serialize(Stream& stream)
    {
        return SkinId::Serialize(stream, model);
    }
};

struct WireBuffer
{
    alignas(4) uint8_t bytes[64]{};
    int length = 0;
};

template <typename Message>
static bool Write(Message& message, WireBuffer& out)
{
    serialize::WriteStream writer(out.bytes, sizeof(out.bytes));
    if (!message.Serialize(writer))
    {
        return false;
    }
    writer.Flush();
    out.length = writer.GetBytesProcessed();
    return true;
}

template <typename Message>
static bool Read(const WireBuffer& in, int length, Message& message)
{
    serialize::ReadStream reader(in.bytes, length);
    return message.Serialize(reader);
}

static bool SameBytes(const WireBuffer& wire, const std::vector<uint8_t>& expected)
{
    return wire.length == static_cast<int>(expected.size()) &&
           std::memcmp(wire.bytes, expected.data(), expected.size()) == 0;
}

static void TestGoldenBytes()
{
    WideTextMessage message{};
    message.text[0] = L'H';
    message.text[1] = L'i';

    WireBuffer wire{};
    CHECK(Write(message, wire));
    CHECK(SameBytes(wire, {0x02, 0x48, 0x00, 0x69, 0x00}));
}

static void TestUtf16Units()
{
    WideTextMessage message{};
    message.text[0] = static_cast<wchar_t>(0x00E9);
    message.text[1] = static_cast<wchar_t>(0xD83D);
    message.text[2] = static_cast<wchar_t>(0xDE00);

    WireBuffer wire{};
    CHECK(Write(message, wire));
    CHECK(SameBytes(wire, {0x03, 0xE9, 0x00, 0x3D, 0xD8, 0x00, 0xDE}));

    WideTextMessage back{};
    CHECK(Read(wire, wire.length, back));
    CHECK(static_cast<uint32_t>(back.text[0]) == 0x00E9);
    CHECK(static_cast<uint32_t>(back.text[1]) == 0xD83D);
    CHECK(static_cast<uint32_t>(back.text[2]) == 0xDE00);
    CHECK(back.text[3] == L'\0');
}

static void TestUnterminatedText()
{
    WideTextMessage message{};
    for (wchar_t& unit : message.text)
    {
        unit = L'A';
    }

    WireBuffer wire{};
    CHECK(Write(message, wire));
    CHECK(wire.length == 1 + (TEXT_BUFFER - 1) * 2);

    WideTextMessage back{};
    CHECK(Read(wire, wire.length, back));
    CHECK(back.text[TEXT_BUFFER - 2] == L'A');
    CHECK(back.text[TEXT_BUFFER - 1] == L'\0');
}

static void TestTruncatedRead()
{
    WireBuffer wire{};
    wire.bytes[0] = 0x05;
    wire.bytes[1] = 0x61;

    WideTextMessage back{};
    CHECK(!Read(wire, 3, back));
}

static void TestSkinRoundTrip()
{
    for (const uint16_t model : {SkinId::CJ, static_cast<uint16_t>(7), SkinId::MAX})
    {
        SkinMessage message{};
        message.model = model;

        WireBuffer wire{};
        CHECK(Write(message, wire));

        SkinMessage back{};
        back.model = 1;
        CHECK(Read(wire, wire.length, back));
        CHECK(back.model == model);
    }
}

static void TestSkinOutOfRange()
{
    WireBuffer wire{};
    serialize::WriteStream writer(wire.bytes, sizeof(wire.bytes));
    CHECK(writer.SerializeBits(SkinId::MAX + 1, 9));
    writer.Flush();

    SkinMessage back{};
    CHECK(!Read(wire, writer.GetBytesProcessed(), back));
}

#if WCHAR_MAX <= 0xFFFF
struct LegacyMessage
{
    wchar_t text[TEXT_BUFFER]{};

    template <typename Stream>
    bool Serialize(Stream& stream)
    {
        serialize_wstring(stream, text, TEXT_BUFFER);
        return true;
    }
};

static void TestMatchesLegacyWindowsLayout()
{
    const wchar_t sample[] = L"Gröve";
    WideTextMessage message{};
    LegacyMessage legacy{};
    std::memcpy(message.text, sample, sizeof(sample));
    std::memcpy(legacy.text, sample, sizeof(sample));

    WireBuffer wire{};
    CHECK(Write(message, wire));

    WireBuffer legacyWire{};
    serialize::WriteStream writer(legacyWire.bytes, sizeof(legacyWire.bytes));
    CHECK(legacy.Serialize(writer));
    writer.Flush();
    legacyWire.length = writer.GetBytesProcessed();

    CHECK(wire.length == legacyWire.length);
    CHECK(std::memcmp(wire.bytes, legacyWire.bytes, sizeof(wire.bytes)) == 0);
}
#endif

int main()
{
    const std::vector<std::pair<const char*, std::function<void()>>> tests = {
        {"golden bytes", TestGoldenBytes},
        {"utf-16 units", TestUtf16Units},
        {"unterminated text", TestUnterminatedText},
        {"truncated read", TestTruncatedRead},
        {"skin round trip", TestSkinRoundTrip},
        {"skin out of range", TestSkinOutOfRange},
#if WCHAR_MAX <= 0xFFFF
        {"legacy windows layout", TestMatchesLegacyWindowsLayout},
#endif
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

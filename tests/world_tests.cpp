#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "packet_stub.h"
#include "network/packets/worldsave.h"
#include "world_save.h"
#include "WorldSave/CWorldSaveStore.h"
#include "WorldSave/CWorldSaveUpload.h"

namespace fs = std::filesystem;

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

static std::vector<uint8_t> MakeSave(size_t payloadSize, uint8_t seed)
{
    std::vector<uint8_t> data = {'B', 'L', 'O', 'C', 'K'};
    for (size_t i = 0; i < payloadSize; i++)
    {
        data.push_back(static_cast<uint8_t>(seed + i * 7));
    }
    uint32_t sum = 0;
    for (uint8_t byte : data)
    {
        sum += byte;
    }
    for (int i = 0; i < 4; i++)
    {
        data.push_back(static_cast<uint8_t>(sum >> (8 * i)));
    }
    return data;
}

static fs::path MakeTempRoot(const char* name)
{
    fs::path root = fs::temp_directory_path() / "coop_world_tests" / name;
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root, ec);
    return root;
}

static void TestCrc()
{
    const char* text = "123456789";
    CHECK(WorldSave::Crc32(reinterpret_cast<const uint8_t*>(text), 9) == 0xCBF43926u);
    CHECK(WorldSave::Crc32(nullptr, 0) == 0u);
}

static void TestGameSaveFormat()
{
    std::vector<uint8_t> save = MakeSave(1000, 3);
    CHECK(WorldSave::IsGameSave(save.data(), save.size()));

    std::vector<uint8_t> flipped = save;
    flipped[100] ^= 0x01;
    CHECK(!WorldSave::IsGameSave(flipped.data(), flipped.size()));

    std::vector<uint8_t> untagged = save;
    untagged[0] = 'X';
    CHECK(!WorldSave::IsGameSave(untagged.data(), untagged.size()));

    CHECK(!WorldSave::IsGameSave(save.data(), 8));
    CHECK(!WorldSave::IsGameSave(nullptr, 0));
    CHECK(!WorldSave::IsGameSave(save.data(), WorldSave::MAX_SIZE + 1));
}

static bool UploadAll(CWorldSaveUpload& upload, const std::vector<uint8_t>& data)
{
    eWorldSaveChunkResult result = eWorldSaveChunkResult::PENDING;
    for (uint32_t offset = 0; offset < data.size(); offset += WorldSave::CHUNK_SIZE)
    {
        const uint32_t length = std::min<uint32_t>(WorldSave::CHUNK_SIZE, static_cast<uint32_t>(data.size()) - offset);
        result = upload.AddChunk(offset, data.data() + offset, length);
        if (result == eWorldSaveChunkResult::REJECTED)
        {
            return false;
        }
    }
    return result == eWorldSaveChunkResult::COMPLETE;
}

static void TestUpload()
{
    std::vector<uint8_t> save = MakeSave(10000, 9);
    const uint32_t size = static_cast<uint32_t>(save.size());
    const uint32_t crc = WorldSave::Crc32(save.data(), save.size());

    CWorldSaveUpload upload;
    CHECK(upload.Begin(4, size, crc));
    CHECK(UploadAll(upload, save));
    CHECK(upload.IsIntact());
    CHECK(upload.GetBaseRevision() == 4);

    CWorldSaveUpload wrongCrc;
    CHECK(wrongCrc.Begin(0, size, crc ^ 1u));
    CHECK(UploadAll(wrongCrc, save));
    CHECK(!wrongCrc.IsIntact());

    CWorldSaveUpload outOfOrder;
    CHECK(outOfOrder.Begin(0, size, crc));
    CHECK(outOfOrder.AddChunk(WorldSave::CHUNK_SIZE, save.data(), 16) == eWorldSaveChunkResult::REJECTED);
    CHECK(!outOfOrder.IsActive());

    CWorldSaveUpload overflow;
    CHECK(overflow.Begin(0, 10, 0));
    CHECK(overflow.AddChunk(0, save.data(), 11) == eWorldSaveChunkResult::REJECTED);

    CWorldSaveUpload tooBig;
    CHECK(!tooBig.Begin(0, WorldSave::MAX_SIZE + 1, 0));
    CHECK(!tooBig.Begin(0, 0, 0));

    CWorldSaveUpload idle;
    CHECK(idle.AddChunk(0, save.data(), 16) == eWorldSaveChunkResult::REJECTED);
}

static void TestWorldNames()
{
    CHECK(CWorldSaveStore::IsValidWorldName("default"));
    CHECK(CWorldSaveStore::IsValidWorldName("grove-street_2"));
    CHECK(!CWorldSaveStore::IsValidWorldName(""));
    CHECK(!CWorldSaveStore::IsValidWorldName(".."));
    CHECK(!CWorldSaveStore::IsValidWorldName("../evil"));
    CHECK(!CWorldSaveStore::IsValidWorldName("a/b"));
    CHECK(!CWorldSaveStore::IsValidWorldName("a\\b"));
    CHECK(!CWorldSaveStore::IsValidWorldName(std::string(33, 'a')));

    CWorldSaveStore store;
    CHECK(!store.Open(MakeTempRoot("names"), "../escape", 3));
}

static void TestStoreLifecycle()
{
    const fs::path root = MakeTempRoot("lifecycle");
    std::vector<uint8_t> first = MakeSave(5000, 1);
    std::vector<uint8_t> second = MakeSave(5000, 2);
    std::vector<uint8_t> third = MakeSave(5000, 3);

    CWorldSaveStore store;
    CHECK(store.Open(root, "w", 1));
    CHECK(!store.HasSave());
    CHECK(store.GetMeta().revision == 0);

    std::vector<uint8_t> broken = first;
    broken[50] ^= 0xFF;
    CHECK(!store.Commit(broken, "x", 1));
    CHECK(store.GetMeta().revision == 0);

    CHECK(store.Commit(first, "CJ", 100));
    CHECK(store.GetMeta().revision == 1);
    CHECK(store.GetMeta().savedBy == "CJ");
    CHECK(fs::exists(root / "w" / "world.b"));

    CWorldSaveStore reopened;
    CHECK(reopened.Open(root, "w", 1));
    CHECK(reopened.HasSave());
    CHECK(reopened.GetMeta().revision == 1);
    CHECK(reopened.GetData() == first);
    CHECK(reopened.GetMeta().savedAt == 100);

    CHECK(reopened.Commit(second, "Sweet", 200));
    CHECK(fs::exists(root / "w" / "backups" / "world-1.b"));
    CHECK(reopened.Commit(third, "Ryder", 300));
    CHECK(reopened.GetMeta().revision == 3);
    CHECK(fs::exists(root / "w" / "backups" / "world-2.b"));
    CHECK(!fs::exists(root / "w" / "backups" / "world-1.b"));

    {
        std::ofstream corrupt(root / "w" / "world.b", std::ios::binary | std::ios::trunc);
        corrupt << "garbage";
    }
    CWorldSaveStore recovered;
    CHECK(recovered.Open(root, "w", 1));
    CHECK(recovered.HasSave());
    CHECK(recovered.GetData() == second);
    CHECK(recovered.GetMeta().revision == 3);

    CHECK(recovered.Commit(first, "Smoke", 400));
    CHECK(recovered.GetMeta().revision == 4);

    {
        std::ofstream manual(root / "w" / "world.b", std::ios::binary | std::ios::trunc);
        manual.write(reinterpret_cast<const char*>(third.data()), static_cast<std::streamsize>(third.size()));
        std::ofstream meta(root / "w" / "world.ini", std::ios::trunc);
        meta << "revision = 4\n";
    }
    CWorldSaveStore restored;
    CHECK(restored.Open(root, "w", 1));
    CHECK(restored.GetData() == third);
    CHECK(restored.GetMeta().revision == 4);
}

static void TestStoreWithoutBackups()
{
    const fs::path root = MakeTempRoot("nobackups");
    std::vector<uint8_t> first = MakeSave(4000, 4);
    std::vector<uint8_t> second = MakeSave(4000, 5);

    CWorldSaveStore store;
    CHECK(store.Open(root, "w", 0));
    CHECK(store.Commit(first, "CJ", 1));
    {
        std::ofstream newer(root / "w" / "world.b", std::ios::binary | std::ios::trunc);
        newer.write(reinterpret_cast<const char*>(second.data()), static_cast<std::streamsize>(second.size()));
    }

    CWorldSaveStore reopened;
    CHECK(reopened.Open(root, "w", 0));
    CHECK(reopened.GetData() == second);
    CHECK(reopened.GetMeta().revision == 2);
}

template <typename PacketT>
static bool RoundTrip(PacketT& in, PacketT& out)
{
    uint8_t buffer[16 * 1024]{};
    serialize::WriteStream writer(buffer, sizeof(buffer));
    if (!in.SerializeWrite(writer))
    {
        return false;
    }
    writer.Flush();
    serialize::ReadStream reader(buffer, writer.GetBytesProcessed());
    return out.SerializeRead(reader);
}

static void TestPackets()
{
    WorldSaveChunkPacket chunk{};
    chunk.revision = 7;
    chunk.offset = 4096;
    chunk.length = 3;
    chunk.data[0] = 1;
    chunk.data[1] = 2;
    chunk.data[2] = 3;
    WorldSaveChunkPacket chunkOut{};
    CHECK(RoundTrip(chunk, chunkOut));
    CHECK(chunkOut.revision == 7 && chunkOut.offset == 4096 && chunkOut.length == 3);
    CHECK(chunkOut.data[2] == 3);

    WorldSaveChunkPacket hostile{};
    hostile.offset = WorldSave::MAX_SIZE;
    hostile.length = 1;
    WorldSaveChunkPacket hostileOut{};
    CHECK(!RoundTrip(hostile, hostileOut));

    WorldSaveInfoPacket info{};
    info.status = eWorldSaveStatus::READY;
    info.revision = 12;
    info.size = 202752;
    info.crc = 0xDEADBEEF;
    info.autosave = true;
    WorldSaveInfoPacket infoOut{};
    CHECK(RoundTrip(info, infoOut));
    CHECK(infoOut.status == eWorldSaveStatus::READY && infoOut.revision == 12);
    CHECK(infoOut.size == 202752 && infoOut.crc == 0xDEADBEEF && infoOut.autosave);

    WorldSaveInfoPacket seeding{};
    seeding.status = eWorldSaveStatus::SEEDING;
    WorldSaveInfoPacket seedingOut{};
    CHECK(RoundTrip(seeding, seedingOut));
    CHECK(seedingOut.status == eWorldSaveStatus::SEEDING);

    WorldSaveUploadBeginPacket empty{};
    WorldSaveUploadBeginPacket emptyOut{};
    CHECK(!RoundTrip(empty, emptyOut));

    WorldSaveUploadResultPacket result{};
    result.result = eWorldSaveUploadResult::STALE;
    result.revision = 5;
    WorldSaveUploadResultPacket resultOut{};
    CHECK(RoundTrip(result, resultOut));
    CHECK(resultOut.result == eWorldSaveUploadResult::STALE && resultOut.revision == 5);
}

static void TestDownloadStatus()
{
    CHECK(WorldSaveStatusForDownload(eWorldSaveStatus::EMPTY, false) == eWorldSaveStatus::EMPTY);
    CHECK(WorldSaveStatusForDownload(eWorldSaveStatus::EMPTY, true) == eWorldSaveStatus::SEEDING);
    CHECK(WorldSaveStatusForDownload(eWorldSaveStatus::READY, true) == eWorldSaveStatus::READY);
    CHECK(WorldSaveStatusForDownload(eWorldSaveStatus::UNAVAILABLE, true) == eWorldSaveStatus::UNAVAILABLE);
}

int main()
{
    const std::vector<std::pair<const char*, std::function<void()>>> tests = {
        {"crc", TestCrc},
        {"game save format", TestGameSaveFormat},
        {"upload", TestUpload},
        {"world names", TestWorldNames},
        {"store lifecycle", TestStoreLifecycle},
        {"store without backups", TestStoreWithoutBackups},
        {"packets", TestPackets},
        {"download status", TestDownloadStatus},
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

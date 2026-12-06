#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

#include "CNetworkThread.h"

enum class eWorldFetchState
{
    IDLE,
    RUNNING,
    READY,
    EMPTY,
    UNSUPPORTED,
    UNAVAILABLE,
    VERSION_MISMATCH,
    WRONG_PASSWORD,
    SEEDING,
    FAILED
};

class CWorldSaveFetcher
{
public:
    static void Start(const char* host, uint16_t port);
    static void Cancel();
    static std::vector<uint8_t> TakeData();

    static eWorldFetchState GetState() { return ms_state; }
    static uint32_t GetReceived() { return ms_nReceived; }
    static uint32_t GetTotal() { return ms_nTotal; }
    static uint32_t GetRevision() { return ms_nRevision; }
    static bool GetAutosave() { return ms_bAutosave; }

private:
    static DWORD WINAPI Run(LPVOID);
    static void SendRequest(ENetPeer* pPeer);
    static void HandlePacket(const uint8_t* data, size_t size);
    static void HandleInfo(serialize::ReadStream& stream);
    static void HandleChunk(serialize::ReadStream& stream);
    static void Finish(eWorldFetchState state);
    static eWorldFetchState GetFailureState();

    inline static CNetworkThread ms_thread;
    inline static std::string ms_sHost;
    inline static uint16_t ms_nPort = 0;
    inline static std::atomic<eWorldFetchState> ms_state = eWorldFetchState::IDLE;
    inline static std::atomic<uint32_t> ms_nReceived = 0;
    inline static std::atomic<uint32_t> ms_nTotal = 0;
    inline static std::atomic<uint32_t> ms_nRevision = 0;
    inline static std::atomic<bool> ms_bAutosave = false;
    inline static uint32_t ms_nExpectedCrc = 0;
    inline static bool ms_bInfoReceived = false;
    inline static bool ms_bConnected = false;
    inline static std::mutex ms_dataMutex;
    inline static std::vector<uint8_t> ms_data;
};

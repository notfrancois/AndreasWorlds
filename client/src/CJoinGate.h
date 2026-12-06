#pragma once

class CJoinGate
{
public:
    static void Init();
    static void Arm();
    static void Open();
    static void Draw();
    static bool IsHolding() { return ms_bHolding; }

private:
    static void ProcessScripts();

    inline static bool ms_bHolding = false;
};

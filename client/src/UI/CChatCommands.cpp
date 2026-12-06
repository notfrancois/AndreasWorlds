#include "stdafx.h"
#include "CChatCommands.h"
#include "CPlayerSkin.h"

static constexpr char kTag[] = "{c7a6ff}[Skin] ";
static const std::wstring kSkinCommand = L"/skin";

static void HandleSkin(const std::wstring& args)
{
    if (args.empty())
    {
        CChat::AddMessage("%s{d6dce8}Your skin is %d. Use /skin <id>, 0 for CJ.", kTag, CPlayerSkin::ms_nLocalSkin);
        return;
    }

    wchar_t* end = nullptr;
    const long model = std::wcstol(args.c_str(), &end, 10);
    const bool parsed = end != args.c_str() && *end == L'\0';
    if (!parsed || model < 0 || model > SkinId::MAX || !CPlayerSkin::IsAvailable(static_cast<uint16_t>(model)))
    {
        CChat::AddMessage("%s{e8b86d}No such skin. Use 0 for CJ or a ped id from data\\peds.ide.", kTag);
        return;
    }

    if (CTheScripts::OnAMissionFlag && CTheScripts::ScriptSpace[CTheScripts::OnAMissionFlag])
    {
        CChat::AddMessage("%s{e8b86d}Change your skin between missions.", kTag);
        return;
    }

    CPlayerSkin::SetLocal(static_cast<uint16_t>(model));
    CChat::AddMessage("%s{d6dce8}Skin %ld set. Others see it; you stay CJ.", kTag, model);
}

bool CChatCommands::Handle(const std::wstring& text)
{
    if (text.compare(0, kSkinCommand.size(), kSkinCommand) != 0)
    {
        return false;
    }

    std::wstring args = text.substr(kSkinCommand.size());
    if (!args.empty() && args[0] != L' ')
    {
        return false;
    }

    const size_t first = args.find_first_not_of(L' ');
    const size_t last = args.find_last_not_of(L' ');
    HandleSkin(first == std::wstring::npos ? std::wstring() : args.substr(first, last - first + 1));
    return true;
}

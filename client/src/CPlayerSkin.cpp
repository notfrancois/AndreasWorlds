#include "stdafx.h"
#include "CPlayerSkin.h"
#include "CConfigLoader.h"
#include "CPedModelInfo.h"

bool CPlayerSkin::IsAvailable(uint16_t model)
{
    if (model == SkinId::CJ)
    {
        return true;
    }

    if (model > SkinId::MAX)
    {
        return false;
    }

    CBaseModelInfo* pModelInfo = CModelInfo::GetModelInfo(model);
    return pModelInfo != nullptr && pModelInfo->GetModelType() == MODEL_INFO_PED;
}

bool CPlayerSkin::Apply(CPlayerPed* pPed, uint16_t model)
{
    if (pPed == nullptr || model == SkinId::CJ || !IsAvailable(model))
    {
        return false;
    }

    CStreaming::RequestModel(model, GAME_REQUIRED);
    CStreaming::LoadAllRequestedModels(false);
    if (CStreaming::ms_aInfoForModel[model].m_nLoadState != LOADSTATE_LOADED)
    {
        return false;
    }

    pPed->DeleteRwObject();
    pPed->SetModelIndex(model);
    CStreaming::SetModelIsDeletable(model);

    const auto* pPedInfo = static_cast<CPedModelInfo*>(CModelInfo::GetModelInfo(model));
    const bool female = pPedInfo->m_nPedType == PED_TYPE_CIVFEMALE || pPedInfo->m_nPedType == PED_TYPE_PROSTITUTE;
    pPed->m_pedSpeech.m_nVoiceGender = female ? 1 : 0;
    return true;
}

void CPlayerSkin::SetLocal(uint16_t model)
{
    ms_nLocalSkin = model;
    CConfigLoader::Save();
    SendLocal();
}

void CPlayerSkin::SendLocal()
{
    if (!CNetwork::m_bAuthenticated)
    {
        return;
    }

    Packets::Players::PlayerSkin packet{};
    packet.model = ms_nLocalSkin;
    GetPacketFactory().Send(packet);
}

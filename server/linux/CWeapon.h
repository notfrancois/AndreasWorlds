#pragma once

#include "PluginBase.h"
#include "eWeaponType.h"
#include "ePedPieceTypes.h"
#include "CVector2D.h"

enum eWeaponState : unsigned int
{
    WEAPONSTATE_READY,
    WEAPONSTATE_FIRING,
    WEAPONSTATE_RELOADING,
    WEAPONSTATE_OUT_OF_AMMO,
    WEAPONSTATE_MELEE_MADECONTACT
};

#include "ShotgunWeapon.h"
#include "reference/Reference.h"

ShotgunWeapon::ShotgunWeapon() : WeaponBase(Textures::SHOTGUN, 2) {
    damage = 4;
    pelletCount = 7;
    spread = 0.35f;
    baseAttackCD = 0.4f;
    recoil = 0.025f;
    knockback = 2.5f;
    tracerWidth = 0.02f;
}

Sound *ShotgunWeapon::getShootSound() const {
    return Sounds::REVOLVER_SHOOT;
}

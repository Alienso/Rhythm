#ifndef RHYTHM_SHOTGUNWEAPON_H
#define RHYTHM_SHOTGUNWEAPON_H


#include "WeaponBase.h"

class ShotgunWeapon : public WeaponBase {
public:
    ShotgunWeapon();

    [[nodiscard]] Sound* getShootSound() const override;
};


#endif //RHYTHM_SHOTGUNWEAPON_H

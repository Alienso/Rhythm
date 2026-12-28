//
// Created by Alienso on 22.3.2025.
//

#ifndef RHYTHM_PISTOLWEAPON_H
#define RHYTHM_PISTOLWEAPON_H


#include "WeaponBase.h"

class PistolWeapon : public WeaponBase {
public:
    PistolWeapon();

    void onRender() const override;
    void onUpdate(float deltaTime, const glm::vec2& shoulderPos) override;

    [[nodiscard]] Sound* getShootSound() const override;

private:
    Sprite mist;
};


#endif //RHYTHM_PISTOLWEAPON_H

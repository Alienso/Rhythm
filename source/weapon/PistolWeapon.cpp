//
// Created by Alienso on 22.3.2025.
//

#include "PistolWeapon.h"
#include "reference/Reference.h"

#include <cmath>

PistolWeapon::PistolWeapon() : WeaponBase(Textures::PISTOL, 6), mist(Textures::MIST, 15) {
    mist.scale = {0.05, 0.05};
    mist.stateMachine.setDuration(1.2f);

    damage = 10;
}

void PistolWeapon::onRender() const {
    mist.onRender();
    WeaponBase::onRender();
}

void PistolWeapon::onUpdate(float deltaTime, const glm::vec2& shoulderPos) {
    WeaponBase::onUpdate(deltaTime, shoulderPos);
    mist.translate = sprite.translate + glm::vec2{std::cos(sprite.rotation), std::sin(sprite.rotation)} * 0.06f; //Around the barrel
}

Sound *PistolWeapon::getShootSound() const {
    return Sounds::REVOLVER_SHOOT;
}

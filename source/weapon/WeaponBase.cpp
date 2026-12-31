//
// Created by Alienso on 22.3.2025.
//

#include "WeaponBase.h"
#include "reference/Global.h"
#include "physics/RayTrace.h"
#include "manager/BeatManager.h"
#include "reference/Configuration.h"

#include <cmath>

static constexpr float muzzleDistance = 0.092f; //From the shoulder, 22 pixels
static constexpr float perfectReloadAnimationTime = 0.15f; //How fast the rest of the reload is played after a perfect one

WeaponBase::WeaponBase(Texture *texture, unsigned int magazineSize) : magazineSize(magazineSize), ammo(magazineSize), sprite(texture) {
    sprite.scale = {0.1, 0.1};
    sprite.stateMachine = SpriteStateMachine(WEAPON_STATE_COUNT, 6);
    sprite.stateMachine.setClips({
        {WEAPON_IDLE,   1, 1.0f},
        {WEAPON_FIRE,   4, 0.18f, false},
        {WEAPON_RELOAD, 6, 2.0f,  false, true},
    });
}

WeaponBase::~WeaponBase() {

}

void WeaponBase::onUpdate(float deltaTime, const glm::vec2& shoulderPos) {
    shoulder = shoulderPos;
    glm::vec2 aim = Global::crosshair->getPos() + Global::camera->getOffset() - shoulder;
    sprite.rotation = std::atan2(aim.y, aim.x);
    sprite.scale.y = aim.x < 0 ? -std::abs(sprite.scale.y) : std::abs(sprite.scale.y); //So the gun is not upside down when aiming left

    currentRecoil *= std::exp(-14.0f * deltaTime);
    sprite.translate = shoulder - glm::vec2{std::cos(sprite.rotation), std::sin(sprite.rotation)} * currentRecoil;

    if (attackCD > 0) {
        attackCD-=deltaTime / BeatManager::getSecondsPerBeat();
    }

    //Count-in on the locked beat, so the player can hear when to press
    if (isReloading() && !reloadCuePlayed && BeatManager::getCurrentBeat() >= perfectReloadBeat - 1.0f) {
        reloadCuePlayed = true;
        //Global::soundEngine->play(Sounds::RELOAD_CUE, 0.3f);
    }

    if (sprite.stateMachine.isFinished()) {
        if (isReloading())
            finishReload();
        sprite.stateMachine.changeState(WEAPON_IDLE);
    }
}

void WeaponBase::onAttack(BeatOffsetType* beatOffset) {

    attackCD = getBeatsToShot(attackCDBeats);
    ammo--;
    currentRecoil = recoil;
    sprite.stateMachine.restart(WEAPON_FIRE);

    //TODO update this so weapon is always heard, but when beat offset is miss, BEAT_MISS sound is also played
    if (beatOffset == BeatOffsetType::MISS) {
        //Global::soundEngine->play(Sounds::BEAT_MISS);
        Global::soundEngine->play(Sounds::REVOLVER_SHOOT_WEAK, weakSoundStrength);
        Global::player->adjustComboPoints(-comboPointsIncrease);
    } else {
        Global::soundEngine->play(getShootSound(), soundStrength);
    }

    glm::vec2 direction = {std::cos(sprite.rotation), std::sin(sprite.rotation)};
    AffineTransformations flash = Particles::MUZZLE_FLASH->getDefaultTransformations();
    flash.translation = shoulder + direction * (muzzleDistance + flash.scale.x * 0.7f); //Flash starts at the left edge of its frame
    flash.rotation = sprite.rotation;
    Global::particleManager->spawnParticle(Particles::MUZZLE_FLASH, flash);

    //Pellets that hit the same entity are added up, because it is invincible for a while after each hit
    std::vector<std::pair<EntityLiving*, int>> hits;
    for (unsigned int i = 0; i < pelletCount; i++) {
        float offset = pelletCount > 1 ? (float)i / (float)(pelletCount - 1) - 0.5f : 0.0f;
        shootPellet(sprite.rotation + offset * spread, hits);
    }

    for (auto& [entity, pellets] : hits) {
        if (entity->damage(damage * pellets, beatOffset) && knockback > 0)
            entity->knockback(direction.x > 0 ? knockback : -knockback);
    }
    if (!hits.empty())
        Global::player->adjustComboPoints(comboPointsIncrease * beatOffset->comboMultiplier);
}

void WeaponBase::shootPellet(float angle, std::vector<std::pair<EntityLiving*, int>>& hits) const {
    glm::vec2 direction = {std::cos(angle), std::sin(angle)};

    //Shoot from the shoulder and not from the muzzle, since muzzle can be inside a wall
    RayTraceResult result = RayTracer::rayTrace(shoulder, shoulder + direction);
    float distance = result.hitType == HIT_TYPE_MISS ? 4.0f : result.distance;

    if (distance > muzzleDistance) {
        AffineTransformations tracer = Particles::TRACER->getDefaultTransformations();
        tracer.translation = shoulder + direction * (muzzleDistance + distance) / 2.0f;
        tracer.rotation = angle - glm::pi<float>() / 2.0f;
        tracer.scale = {tracerWidth, (distance - muzzleDistance) / 2.0f};
        Global::particleManager->spawnParticle(Particles::TRACER, tracer);
    }

    if (result.hitType == HIT_TYPE_MISS)
        return;

    AffineTransformations spark = Particles::IMPACT->getDefaultTransformations();
    spark.translation = result.hitPoint;
    Global::particleManager->spawnParticle(Particles::IMPACT, spark);

    if (result.hitType == HIT_TYPE_ENTITY) {
        for (auto& hit : hits) {
            if (hit.first == result.entityHit) {
                hit.second++;
                return;
            }
        }
        hits.emplace_back(result.entityHit, 1);
    }
}

void WeaponBase::onReloadPressed() {
    if (!isReloading()) {
        startReload();
        return;
    }
    if (reloadAttemptUsed)
        return;

    //Negative before the beat. Presses up to and including the beat before the perfect one are ignored
    float offset = (BeatManager::getCurrentBeat() - perfectReloadBeat) * BeatManager::getSecondsPerBeat();
    if (offset < Configuration::allowedBeatOffsetGood - BeatManager::getSecondsPerBeat())
        return;
    reloadAttemptUsed = true;

    Global::crosshair->showReloadPress((int)perfectReloadBeat);
    if (BeatOffsetType::from(std::abs(offset)) != BeatOffsetType::MISS) {
        finishReload();
        sprite.stateMachine.setTimeLeft(perfectReloadAnimationTime); //Rest of the animation is only visual
    }
}

void WeaponBase::finishReload() {
    ammo = magazineSize;
    Global::soundEngine->play(Sounds::RELOAD_END, 0.35f);
    attackCD = getBeatsToShot(1);
}

float WeaponBase::getBeatsToShot(int beatCount) {
    float beat = BeatManager::getCurrentBeat();
    return std::round(beat) + (float)beatCount - beat - Configuration::allowedBeatOffsetGood / BeatManager::getSecondsPerBeat();
}

void WeaponBase::startReload() {
    if (isReloading() || ammo == magazineSize)
        return;
    reloadAttemptUsed = false;
    reloadCuePlayed = false;
    Global::soundEngine->play(Sounds::RELOAD_START, 0.15f);

    //If started slightly before a beat, that beat counts as the current one and not as the next
    float beat = BeatManager::getCurrentBeat();
    perfectReloadBeat = std::floor(beat + Configuration::allowedBeatOffsetGood / BeatManager::getSecondsPerBeat()) + 2.0f;

    //Without a perfect second press it finishes two beats after it
    sprite.stateMachine.restart(WEAPON_RELOAD, (perfectReloadBeat + 2.0f - beat) * BeatManager::getSecondsPerBeat());
}

void WeaponBase::onUnequip() {
    sprite.stateMachine.restart(WEAPON_IDLE); //Reload is lost
}

void WeaponBase::onRender() const {
    sprite.onRender();
}

bool WeaponBase::canAttack() const {
    return attackCD <= 0 && ammo > 0 && !isReloading();
}

bool WeaponBase::isReloading() const {
    return sprite.stateMachine.getState() == WEAPON_RELOAD && ammo < magazineSize; //After a perfect reload only the animation is left
}

bool WeaponBase::isPerfectReloadBeat(int beat) const {
    return isReloading() && !reloadAttemptUsed && beat == (int)perfectReloadBeat;
}

unsigned int WeaponBase::getAmmo() const {
    return ammo;
}

unsigned int WeaponBase::getMagazineSize() const {
    return magazineSize;
}

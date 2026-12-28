#include "MeleeWeapon.h"
#include "reference/Global.h"
#include "reference/GameClock.h"

#include <algorithm>

MeleeWeapon::MeleeWeapon(Texture* texture) : sprite(texture) {
    sprite.scale = {0.2, 0.2};
    sprite.stateMachine = SpriteStateMachine(1, frameCount);
    sprite.stateMachine.setClips({{0, frameCount, swingDuration, false}});
}

void MeleeWeapon::startSwing(BeatOffsetType* beatOffset, float facing) {
    this->beatOffset = beatOffset;
    this->facing = facing;
    swinging = true;
    alreadyHit.clear();
    sprite.invertTex = facing < 0;
    sprite.stateMachine.restart(0);

    if (beatOffset == BeatOffsetType::MISS)
        Global::player->adjustComboPoints(-comboPointsIncrease);
    Global::soundEngine->play(Sounds::SLASH_1, beatOffset == BeatOffsetType::MISS ? 0.2f : 0.6f);
}

void MeleeWeapon::cancelSwing() {
    swinging = false;
}

void MeleeWeapon::onUpdate(const glm::vec2& playerPos) {
    if (!swinging)
        return;

    sprite.translate = playerPos;
    if (sprite.stateMachine.isFinished()) {
        swinging = false;
        return;
    }

    unsigned int frame = sprite.stateMachine.getAnimationFrame();
    if (frame >= firstHitFrame && frame <= lastHitFrame)
        hitEntities(playerPos);
}

void MeleeWeapon::hitEntities(const glm::vec2& playerPos) {
    AxisAlignedBB area = {std::min(playerPos.x, playerPos.x + facing * reach.x), playerPos.y - reach.y,
                          std::max(playerPos.x, playerPos.x + facing * reach.x), playerPos.y + reach.y};

    for (EntityLiving* entity : Global::entityManger->loadedEntities) {
        if (!entity->isAlive || !area.intersects(entity->collisionBB))
            continue;
        if (std::find(alreadyHit.begin(), alreadyHit.end(), entity) != alreadyHit.end())
            continue;

        if (alreadyHit.empty())
            Global::player->adjustComboPoints(comboPointsIncrease * beatOffset->comboMultiplier);
        alreadyHit.push_back(entity);

        entity->damage(damage, beatOffset, true);
        entity->knockback(facing * knockback);
        GameClock::freeze(hitStop);

        AffineTransformations spark = Particles::IMPACT->getDefaultTransformations();
        spark.scale *= 1.6f;
        spark.translation = {(std::max(area.minX, entity->collisionBB.minX) + std::min(area.maxX, entity->collisionBB.maxX)) / 2.0f, playerPos.y};
        Global::particleManager->spawnParticle(Particles::IMPACT, spark);
    }
}

void MeleeWeapon::onRender() const {
    if (swinging)
        sprite.onRender();
}

bool MeleeWeapon::isSwinging() const {
    return swinging;
}

float MeleeWeapon::getSwingDuration() const {
    return swingDuration;
}

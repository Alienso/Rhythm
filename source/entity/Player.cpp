//
// Created by Alienso on 10.8.2024.
//

#include "Player.h"
#include "reference/Global.h"
#include "physics/RayTrace.h"

Player::Player() : EntityLiving(Textures::PLAYER) {

    Global::physicsEngine->registerEntity(this);
    Global::player = this;
    speedModifier = 1.2f;

    sprite.scale = glm::vec2(0.1, 0.1);
    sprite.stateMachine = SpriteStateMachine(9, 8);
    sprite.stateMachine.setTexturesCount({6, 8, 6, 4, 6, 2, 4, 6, 6});
    commonStates[STATE_DEATH] = 2;
    commonStates[STATE_HURT] = 5;

    rebuildCollisionBoxes();

    collisionSprite.scale = { (collisionBB.maxX - collisionBB.minX) / 2.0f, (collisionBB.maxY - collisionBB.minY) / 2.0f };

    currentWeapon = Weapons::PISTOL;
}

Player::Player(glm::vec2 position) : Player() {
    moveTo(position.x, position.y);
}

void Player::onUpdate(float deltaTime) {
    EntityLiving::onUpdate(deltaTime);
    currentWeapon->onUpdate(deltaTime, pos_);
    comboDecayTimer -= deltaTime;
    if (comboDecayTimer <= 0) {
        adjustComboPoints(-((float) Configuration::comboDecayAmount * deltaTime));
    }
}

void Player::onRender() const {
    Entity::onRender();
    currentWeapon->onRender();
}

void Player::rebuildCollisionBoxes() {
    collisionBB = {(pos_.x - 0.4533f * sprite.scale.x), pos_.y - 1.0f * sprite.scale.y,
                   (pos_.x + 0.4533f * sprite.scale.x), pos_.y + 0.4167f * sprite.scale.y};
    collisionSprite.translate = { (collisionBB.maxX + collisionBB.minX) / 2.0f, (collisionBB.maxY + collisionBB.minY) / 2.0f };
}

bool Player::canAttack() const {
    return currentWeapon->canAttack();
}

void Player::attack(BeatOffsetType* beatOffset) {
    currentWeapon->onAttack(beatOffset);
}

void Player::adjustComboPoints(float value) {
    comboPoints+= value;
    if (value > 0)
        resetBeatDecayTimer();
    if (comboPoints < 0)
        comboPoints = 0;
    else if (comboPoints > (float)RhythmMultiplier::getMaxComboPoints())
        comboPoints = (float)RhythmMultiplier::getMaxComboPoints();
    if ((unsigned int)comboPoints < getCurrentRhythmMultiplier()->comboPointsRequired) { //If points drop below min
        if (rhythmMultiplierIndex > 0)
            rhythmMultiplierIndex--;
    }
    if ((unsigned int)comboPoints >= getNextRhythmMultiplier()->comboPointsRequired){
        if (rhythmMultiplierIndex < RhythmMultiplier::levels.size() - 1) //If not max level
            rhythmMultiplierIndex++;
    }
}

RhythmMultiplier* Player::getCurrentRhythmMultiplier() const {
    assert(rhythmMultiplierIndex < RhythmMultiplier::levels.size());
    return RhythmMultiplier::levels[rhythmMultiplierIndex];
}
RhythmMultiplier* Player::getNextRhythmMultiplier() const {
    assert(rhythmMultiplierIndex < RhythmMultiplier::levels.size());
    if (rhythmMultiplierIndex == RhythmMultiplier::levels.size() - 1)
        return RhythmMultiplier::levels[rhythmMultiplierIndex];
    return RhythmMultiplier::levels[rhythmMultiplierIndex + 1];
}

void Player::resetBeatDecayTimer() {
    comboDecayTimer = Configuration::comboDecayDelay;
}

//
// Created by Alienso on 10.8.2024.
//

#include "Player.h"
#include "reference/Global.h"
#include "render/sprite/SpriteStates.h"

#include <algorithm>

static constexpr float afterImageDuration = 0.22f;
static constexpr float afterImageInterval = 0.03f;

//Where the shoulder is in every frame of the animations that are drawn without arms. Printed by make_assets.py
static const std::vector<glm::vec2> idleShoulders = {{22, 24}, {22, 24}, {22, 23}, {22, 24}};
static const std::vector<glm::vec2> jumpShoulders = {{24, 23}, {23, 23}, {23, 22}, {22, 24}};
static const std::vector<glm::vec2> runShoulders = {{23, 25}, {23, 24}, {23, 24}, {23, 25}, {23, 24}, {23, 24}};

Player::Player() : EntityLiving(Textures::PLAYER) {

    Global::physicsEngine->registerEntity(this);
    Global::player = this;
    speedModifier = 1.2f;

    currentWeapon = Weapons::PISTOL;
    meleeWeapon = Weapons::CLEAVER;

    sprite.scale = glm::vec2(0.1, 0.1);
    sprite.stateMachine = SpriteStateMachine(11, 8);
    sprite.stateMachine.setClips({ //Same order as PlayerStates
        {PLAYER_PUNCH,       6, 0.35f, false, false, 1},
        {PLAYER_WHIP,        8, 0.45f, false, false, 1},
        {PLAYER_DEATH,       6, 0.8f,  false, false, 3},
        {PLAYER_JUMP,        3, 0.45f, false},
        {PLAYER_DOUBLE_JUMP, 6, 0.5f,  false},
        {PLAYER_HURT,        2, 0.25f, false, false, 2},
        {PLAYER_IDLE,        4, 1.0f,  true,  true},
        {PLAYER_KICK,        6, 0.4f,  false, false, 1},
        {PLAYER_RUN,         6, 0.5f},
        {PLAYER_SLASH, MeleeWeapon::frameCount, meleeWeapon->getSwingDuration(), false, false, 1},
        {PLAYER_DASH,        3, Configuration::dashDuration, false, false, 1},
        {PLAYER_JUMP,        2, 0.2f,  false, false, 0, 2}, //PLAYER_FALL
    });
    sprite.stateMachine.restart(PLAYER_IDLE);
    commonStates[STATE_DEATH] = PLAYER_DEATH;
    commonStates[STATE_HURT] = PLAYER_HURT;
    commonStates[STATE_IDLE] = PLAYER_IDLE;
    commonStates[STATE_MOVE] = PLAYER_RUN;

    rebuildCollisionBoxes();

    collisionSprite.scale = { (collisionBB.maxX - collisionBB.minX) / 2.0f, (collisionBB.maxY - collisionBB.minY) / 2.0f };
}

Player::Player(glm::vec2 position) : Player() {
    moveTo(position.x, position.y);
}

void Player::onUpdate(float deltaTime) {
    EntityLiving::onUpdate(deltaTime);

    if (isAlive) {
        updateAction(deltaTime);
        updateAnimation();
    }
    updateAfterImages(deltaTime);
    currentWeapon->onUpdate(deltaTime, getShoulderPos());

    comboDecayTimer -= deltaTime;
    if (comboDecayTimer <= 0) {
        adjustComboPoints(-((float) Configuration::comboDecayAmount * deltaTime));
    }
}

void Player::updateAction(float deltaTime) {
    airTime = onGround ? 0.0f : airTime + deltaTime;
    if (onGround)
        airDashUsed = false;
    dashCooldown -= deltaTime;

    if (action == ACTION_DASH) {
        dashTime -= deltaTime;
        movementVec.y = 0; //Fly in a straight line
        if (dashTime <= 0) {
            action = ACTION_NORMAL;
            movementVec.x = moveInput;
        }
    }
    else if (action == ACTION_MELEE) {
        meleeWeapon->onUpdate(pos_);
        if (!meleeWeapon->isSwinging())
            action = ACTION_NORMAL;
    }
}

void Player::updateAnimation() {
    if (action != ACTION_NORMAL) {
        sprite.invertTex = actionFacing < 0;
        return;
    }

    float side = getAimSide();
    sprite.invertTex = side < 0;

    //Short delay, so tiny bumps don't start the jump animation
    if (movementVec.y > 0)
        sprite.stateMachine.changeState(PLAYER_JUMP);
    else if (airTime > 0.05f)
        sprite.stateMachine.changeState(PLAYER_FALL);
    else if (moveInput != 0)
        sprite.stateMachine.changeState(PLAYER_RUN);
    else
        sprite.stateMachine.changeState(PLAYER_IDLE);

    //Aiming at one side while running to the other
    sprite.stateMachine.setReversed(sprite.stateMachine.getState() == PLAYER_RUN && moveInput * side < 0);
}

void Player::updateAfterImages(float deltaTime) {
    for (AfterImage& image : afterImages)
        image.timeLeft -= deltaTime;
    while (!afterImages.empty() && afterImages.front().timeLeft <= 0)
        afterImages.erase(afterImages.begin());

    if (action != ACTION_DASH)
        return;
    nextAfterImage -= deltaTime;
    if (nextAfterImage <= 0) {
        nextAfterImage = afterImageInterval;
        afterImages.push_back({pos_, sprite.stateMachine.getRow(), sprite.stateMachine.getAnimationFrame(), sprite.invertTex, afterImageDuration});
    }
}

void Player::onRender() const {
    for (const AfterImage& image : afterImages)
        sprite.drawFrame(image.pos, image.row, image.frame, image.inverted, {0.33f, 0.78f, 0.6f, 0.85f}, 0.55f * image.timeLeft / afterImageDuration);

    Entity::onRender();

    //Other animations have arms of their own
    unsigned int state = sprite.stateMachine.getState();
    if (state == PLAYER_IDLE || state == PLAYER_RUN || state == PLAYER_JUMP || state == PLAYER_FALL)
        currentWeapon->onRender();
    if (action == ACTION_MELEE)
        meleeWeapon->onRender();
}

float Player::getAimSide() const {
    return Global::crosshair->getPos().x + Global::camera->getOffset().x < pos_.x ? -1.0f : 1.0f;
}

glm::vec2 Player::getShoulderPos() const {
    unsigned int state = sprite.stateMachine.getState();
    const std::vector<glm::vec2>& shoulders = state == PLAYER_RUN ? runShoulders : state == PLAYER_JUMP || state == PLAYER_FALL ? jumpShoulders : idleShoulders;
    glm::vec2 shoulder = shoulders[sprite.stateMachine.getAnimationFrame() % shoulders.size()];

    //Frame is 48x48, with player's position in the center
    glm::vec2 offset = {(shoulder.x - 24.0f) / 24.0f * sprite.scale.x, (24.0f - shoulder.y) / 24.0f * sprite.scale.y};
    return pos_ + glm::vec2{sprite.invertTex ? -offset.x : offset.x, offset.y};
}

void Player::setMoveInput(float direction) {
    moveInput = direction;
    if (action == ACTION_NORMAL)
        movementVec.x = direction;
    else if (action == ACTION_MELEE)
        movementVec.x = onGround ? direction * 0.35f : direction;
}

void Player::jump() {
    if (!onGround || !jumpReleased || action != ACTION_NORMAL)
        return;
    jumpReleased = false;
    movementVec.y = Configuration::jumpStrength;
    onGround = false;
}

void Player::releaseJump() {
    jumpReleased = true;
    if (movementVec.y > 0) //This does need to occur only once
        movementVec.y /= Configuration::jumpBounciness;
}

void Player::meleeAttack(BeatOffsetType* beatOffset) {
    if (action != ACTION_NORMAL)
        return;
    Global::crosshair->showBeatFeedback(beatOffset);
    action = ACTION_MELEE;
    actionFacing = getAimSide();
    meleeWeapon->startSwing(beatOffset, actionFacing);
    sprite.stateMachine.restart(PLAYER_SLASH);
}

void Player::dash() {
    if (action == ACTION_DASH || dashCooldown > 0 || airDashUsed)
        return;
    meleeWeapon->cancelSwing();
    action = ACTION_DASH;
    actionFacing = moveInput != 0 ? moveInput : getAimSide();
    dashTime = Configuration::dashDuration;
    dashCooldown = Configuration::dashCooldown;
    invincibilityTime = std::max(invincibilityTime, Configuration::dashDuration);
    airDashUsed = !onGround;
    nextAfterImage = 0.0f;
    movementVec = {actionFacing * Configuration::dashStrength, 0.0f};
    sprite.stateMachine.restart(PLAYER_DASH);
}

void Player::equip(WeaponBase* weapon) {
    if (weapon == currentWeapon)
        return;
    currentWeapon->onUnequip();
    currentWeapon = weapon;
}

void Player::rebuildCollisionBoxes() {
    collisionBB = {(pos_.x - 0.4533f * sprite.scale.x), pos_.y - 1.0f * sprite.scale.y,
                   (pos_.x + 0.4533f * sprite.scale.x), pos_.y + 0.4167f * sprite.scale.y};
    collisionSprite.translate = { (collisionBB.maxX + collisionBB.minX) / 2.0f, (collisionBB.maxY + collisionBB.minY) / 2.0f };
}

bool Player::canAttack() const {
    return action == ACTION_NORMAL && currentWeapon->canAttack();
}

void Player::attack(BeatOffsetType* beatOffset) {
    Global::crosshair->showBeatFeedback(beatOffset);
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

//
// Created by Alienso on 10.8.2024.
//

#ifndef RHYTHM_PLAYER_H
#define RHYTHM_PLAYER_H


#include "EntityLiving.h"
#include "reference/Reference.h"
#include "weapon/WeaponBase.h"
#include "weapon/MeleeWeapon.h"
#include "sound/BeatOffsetType.h"

#include "gameplay/RhythmMultiplier.h"

class Rhythm; //For debugging purposes

enum PlayerAction{
    ACTION_NORMAL, ACTION_MELEE, ACTION_DASH
};

class Player : public EntityLiving {

public:
    Player();
    explicit Player(glm::vec2 position);

    void onUpdate(float deltaTime) override;
    void onRender() const override;

    [[nodiscard]] bool canAttack() const;
    void attack(BeatOffsetType* beatOffset);
    void meleeAttack(BeatOffsetType* beatOffset);
    void dash();
    void jump();
    void releaseJump();
    void setMoveInput(float direction); //-1, 0 or 1
    void equip(WeaponBase* weapon);
    void adjustComboPoints(float value);
    [[nodiscard]] RhythmMultiplier* getCurrentRhythmMultiplier() const;
    [[nodiscard]] RhythmMultiplier* getNextRhythmMultiplier() const;

    WeaponBase* currentWeapon;
    MeleeWeapon* meleeWeapon;

protected:
    void rebuildCollisionBoxes() override;

private:
    struct AfterImage {
        glm::vec2 pos;
        unsigned int row, frame;
        bool inverted;
        float timeLeft;
    };

    PlayerAction action = ACTION_NORMAL;
    float actionFacing = 1.0f; //Side that current melee attack or dash is going to
    float moveInput = 0.0f;
    float dashTime = 0.0f;
    float dashCooldown = 0.0f;
    float airTime = 0.0f;
    bool jumpReleased = true;
    bool airDashUsed = false;
    float nextAfterImage = 0.0f;
    std::vector<AfterImage> afterImages;

    void updateAction(float deltaTime);
    void updateAnimation();
    void updateAfterImages(float deltaTime);
    [[nodiscard]] float getAimSide() const;
    [[nodiscard]] glm::vec2 getShoulderPos() const;

    float comboDecayTimer = 0;
    float comboPoints = 0.0f;
    unsigned int rhythmMultiplierIndex = 0;

    void resetBeatDecayTimer();

    friend Rhythm; //For debugging purposes

};


#endif //RHYTHM_PLAYER_H

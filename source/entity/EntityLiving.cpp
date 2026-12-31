//
// Created by Alienso on 24.8.2024.
//

#include "EntityLiving.h"
#include "render/sprite/SpriteStates.h"
#include "reference/Global.h"
#include "level/Level.h"
#include "manager/BeatManager.h"

#include <algorithm>
#include <cmath>

static constexpr float fadeOutDuration = 0.35f; //For entities without a death animation

EntityLiving::EntityLiving(Texture *texture) : Entity(texture) {

}

EntityLiving::EntityLiving(Texture *texture, glm::vec2 pos) : Entity(texture, pos) {

}

EntityLiving::~EntityLiving() {
    for (auto& task: aiTasks){
        delete task;
    }
}

void EntityLiving::onUpdate(float deltaTime) {

    flashTime = std::max(flashTime - deltaTime, 0.0f);
    sprite.tint.a = flashTime > 0 ? 0.85f : 0.0f;

    if (!isAlive) {
        despawnTime -= deltaTime;
        if (commonStates[STATE_DEATH] == NO_STATE)
            sprite.alpha = std::max(despawnTime / fadeOutDuration, 0.0f);
        return;
    }

    invincibilityTime-=deltaTime;
    if (invincibilityTime < 0)
        invincibilityTime = 0;

    if (staggerTime > 0) {
        staggerTime -= deltaTime;
        movementVec.x *= std::exp(-8.0f * deltaTime);
        return;
    }

    updateAiTasks(deltaTime);
}

void EntityLiving::updateAiTasks(float deltaTime) {

    if (aiTasks.empty())
        return;

    //TODO interruptible
    if (currentTask == nullptr) {
        for (AiTaskBase* task: aiTasks) {
            if (task->shouldExecute()){
                currentTask = task;
                currentTask->startExecuting();
                break;
            }
        }
    }

    if (currentTask == nullptr)
        return;

    if (currentTask->shouldContinueExecuting()){
        currentTask->updateTask(deltaTime);
    }else{
        currentTask->resetTask();
        currentTask = nullptr;
    }
}

bool EntityLiving::damage(int amount, BeatOffsetType* beatOffset, bool ignoreInvincibility) {

    if (!isAlive || (invincibilityTime > 0 && !ignoreInvincibility))
        return false;

    health -= amount * Global::player->getCurrentRhythmMultiplier()->damageMultiplier * beatOffset->damageMultiplier;
    invincibilityTime = 0.5f * BeatManager::getSecondsPerBeat();
    flashTime = 0.08f;

    if (health > 0) {
        playCommonState(STATE_HURT);
        return true;
    }

    health = 0;
    isAlive = false;
    movementVec.x = 0;
    playCommonState(STATE_DEATH);
    despawnTime = commonStates[STATE_DEATH] == NO_STATE ? fadeOutDuration : sprite.stateMachine.getDuration(commonStates[STATE_DEATH]);
    Global::entityManger->scheduleDeSpawn(this, despawnTime);
    Level::increaseScore(scoreValue, beatOffset->scoreMultiplier);
    return true;
}

void EntityLiving::knockback(float strength) {
    if (!isAlive || staggerImmune)
        return;
    movementVec.x = strength;
    staggerTime = 0.25f;
}

void EntityLiving::playCommonState(CommonEntityStates state) {
    if (commonStates[state] != NO_STATE)
        sprite.stateMachine.changeState(commonStates[state]);
}

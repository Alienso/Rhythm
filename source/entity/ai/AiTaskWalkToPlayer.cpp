//
// Created by Alienso on 24.8.2024.
//

#include "AiTaskWalkToPlayer.h"
#include "reference/Global.h"

AiTaskWalkToPlayer::AiTaskWalkToPlayer(EntityLiving *entity) : entity(entity) {

}

bool AiTaskWalkToPlayer::shouldExecute() {
    return shouldContinueExecuting();
}

bool AiTaskWalkToPlayer::shouldContinueExecuting() {
    return glm::abs(Global::player->pos().x - entity->pos().x) > entity->sprite.scale.x / 4.0f;
}

void AiTaskWalkToPlayer::startExecuting() {
    entity->playCommonState(STATE_MOVE);
}

void AiTaskWalkToPlayer::resetTask() {
    entity->movementVec.x = 0;
    entity->playCommonState(STATE_IDLE);
}

void AiTaskWalkToPlayer::updateTask(float deltaTime) {
    float direction = Global::player->pos().x > entity->pos().x ? 1.0f : -1.0f;
    entity->movementVec.x = direction;
    entity->playCommonState(STATE_MOVE);
    entity->sprite.invertTex = direction > 0;
}

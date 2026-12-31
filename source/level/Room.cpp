//
// Created by Alienso on 20.4.2025.
//

#include "Room.h"
#include <cassert>

void Room::start() {
    if (status == WAITING)
        changeStatus(waves.empty() ? FINISHED : WAVE_DELAY);
}

bool Room::checkTriggers(AxisAlignedBB& playerBB) {
    bool isActivated = false;
    for (Trigger& trigger : triggers) {
        if (trigger.isUsed || !trigger.bounds.intersects(playerBB))
            continue;
        trigger.isUsed = true;
        isActivated = true;
        for (const TriggerAction& action : trigger.actions)
            action(*this);
    }
    return isActivated;
}

void Room::changeStatus(RoomStatus newStatus) {
    status = newStatus;
    timer = 0.0f;
}

void Room::onUpdate(float deltaTime) {
    if (status == WAITING || status == FINISHED)
        return;

    timer += deltaTime;
    Wave& currentWave = waves[currentWaveIndex];

    if (status == WAVE_DELAY) {
        if (timer >= currentWave.startDelay)
            changeStatus(WAVE_IN_PROGRESS);
        return;
    }

    while (currentWave.getNextSpawn() != nullptr && timer >= currentWave.getNextSpawn()->spawnDelay) {
        currentWave.spawnNext();
        enemiesAlive++;
    }
    if (currentWave.getNextSpawn() != nullptr)
        return; //Wave can't end until everyone has spawned

    bool isLastWave = currentWaveIndex + 1 == waves.size();
    if (isLastWave && enemiesAlive == 0) {
        changeStatus(FINISHED);
    } else if (!isLastWave && enemiesAlive <= currentWave.minEnemiesAliveForNext) {
        currentWaveIndex++;
        changeStatus(WAVE_DELAY);
    }
}

void Room::onEnemyDied() {
    enemiesAlive--;
    assert(enemiesAlive >= 0);
}

bool Room::isLocked() const {
    return status == WAVE_DELAY || status == WAVE_IN_PROGRESS;
}

//
// Created by Alienso on 20.4.2025.
//

#include "Room.h"
#include <cassert>

void Room::start() {
    if (status == WAITING)
        changeStatus(weaves.empty() ? FINISHED : WEAVE_DELAY);
}

void Room::changeStatus(RoomStatus newStatus) {
    status = newStatus;
    timer = 0.0f;
}

void Room::onUpdate(float deltaTime) {
    if (status == WAITING || status == FINISHED)
        return;

    timer += deltaTime;
    Weave& currentWeave = weaves[currentWeaveIndex];

    if (status == WEAVE_DELAY) {
        if (timer >= currentWeave.startDelay)
            changeStatus(WEAVE_IN_PROGRESS);
        return;
    }

    while (currentWeave.getNextSpawn() != nullptr && timer >= currentWeave.getNextSpawn()->spawnDelay) {
        currentWeave.spawnNext();
        enemiesAlive++;
    }
    if (currentWeave.getNextSpawn() != nullptr)
        return; //Weave can't end until everyone has spawned

    bool isLastWeave = currentWeaveIndex + 1 == weaves.size();
    if (isLastWeave && enemiesAlive == 0) {
        changeStatus(FINISHED);
    } else if (!isLastWeave && enemiesAlive <= currentWeave.minEnemiesAliveForNext) {
        currentWeaveIndex++;
        changeStatus(WEAVE_DELAY);
    }
}

void Room::onEnemyDied() {
    enemiesAlive--;
    assert(enemiesAlive >= 0);
}

bool Room::isLocked() const {
    return status == WEAVE_DELAY || status == WEAVE_IN_PROGRESS;
}

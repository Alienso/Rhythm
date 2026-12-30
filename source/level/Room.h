//
// Created by Alienso on 20.4.2025.
//

#ifndef RHYTHM_ROOM_H
#define RHYTHM_ROOM_H

#include <vector>
#include <glm/vec2.hpp>
#include "Weave.h"

enum RoomStatus {
    WAITING, WEAVE_DELAY, WEAVE_IN_PROGRESS, FINISHED
};

class Room {
public:
    void onUpdate(float deltaTime);
    void start();
    void onEnemyDied();
    [[nodiscard]] bool isLocked() const;

    glm::vec2 cameraBoundaries = {0,0}; //TODO
    std::vector<Weave> weaves;

private:
    unsigned int currentWeaveIndex = 0;
    int enemiesAlive = 0;
    float timer = 0.0f;
    RoomStatus status = WAITING;

    void changeStatus(RoomStatus newStatus);
};


#endif //RHYTHM_ROOM_H

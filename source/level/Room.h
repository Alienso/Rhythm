//
// Created by Alienso on 20.4.2025.
//

#ifndef RHYTHM_ROOM_H
#define RHYTHM_ROOM_H

#include <optional>
#include <vector>
#include "TriggerAction.h"
#include "Wave.h"
#include "physics/AxisAlignedBB.h"

enum RoomStatus {
    WAITING, WAVE_DELAY, WAVE_IN_PROGRESS, FINISHED
};

struct Trigger {
    AxisAlignedBB bounds; //In world units
    std::vector<TriggerAction> actions;
    bool isUsed = false;
};

class Room {
public:
    void onUpdate(float deltaTime);
    bool checkTriggers(AxisAlignedBB& playerBB);
    void start();
    void onEnemyDied();
    [[nodiscard]] bool isLocked() const;

    std::optional<AxisAlignedBB> bounds; //In world units. Rooms without it don't limit the camera
    std::vector<Trigger> triggers;
    std::vector<Wave> waves;

private:
    unsigned int currentWaveIndex = 0;
    int enemiesAlive = 0;
    float timer = 0.0f;
    RoomStatus status = WAITING;

    void changeStatus(RoomStatus newStatus);
};


#endif //RHYTHM_ROOM_H

//
// Created by Alienso on 20.4.2025.
//

#ifndef RHYTHM_WAVE_H
#define RHYTHM_WAVE_H

#include <vector>
#include <glm/vec2.hpp>
#include "entity/EntityLiving.h"

struct EntitySpawn {
    EntitySpawn(glm::vec2 pos, EntityLiving* entity, float spawnDelay);
    glm::vec2 pos;
    EntityLiving* entity;
    float spawnDelay = 0;
};

class Wave {
public:
    Wave(float startDelay, int minEnemiesAlive, std::vector<EntitySpawn>& spawns);

    void spawnNext();
    EntitySpawn* getNextSpawn();

    float startDelay = 0;
    int minEnemiesAliveForNext = 0;
    std::vector<EntitySpawn> spawns;

private:
    unsigned int currentSpawnIndex = 0;
};


#endif //RHYTHM_WAVE_H

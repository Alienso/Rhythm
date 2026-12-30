//
// Created by Alienso on 20.4.2025.
//

#include <algorithm>

#include "Wave.h"
#include "reference/Global.h"

static int sortBySpawnDelay(const EntitySpawn& x, const EntitySpawn& y){
    return x.spawnDelay < y.spawnDelay;
}

EntitySpawn::EntitySpawn(glm::vec2 pos, EntityLiving *entity, float spawnDelay) : pos(pos), entity(entity), spawnDelay(spawnDelay) {

}

Wave::Wave(float startDelay, int minEnemiesAlive, std::vector<EntitySpawn> &spawns) : startDelay(startDelay), minEnemiesAliveForNext(minEnemiesAlive), spawns(spawns) {
    std::sort(this->spawns.begin(), this->spawns.end(), sortBySpawnDelay);
}

void Wave::spawnNext() {
    assert(currentSpawnIndex < spawns.size());
    Global::entityManger->spawnEntity(spawns[currentSpawnIndex++].entity);
}

EntitySpawn* Wave::getNextSpawn() {
    if (currentSpawnIndex >= spawns.size())
        return nullptr;
    return &spawns[currentSpawnIndex];
}
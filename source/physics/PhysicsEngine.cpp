//
// Created by Alienso on 10.8.2024.
//

#include "PhysicsEngine.h"
#include "reference/Global.h"

#include <algorithm>
#include <cmath>

static constexpr float eps = 0.000001f;
static constexpr float maxStepInTiles = 0.4f; // Has to be less than half of the narrowest entity's width

PhysicsEngine::PhysicsEngine() {
    Global::physicsEngine = this;
}

void PhysicsEngine::onUpdate(float deltaTime) {

    for (Entity* entity : physicsEntities) {

        if (!entity->onGround) {
            float gravityStr = Configuration::gravityStrength;
            if (entity->movementVec.y < 0.0f)
                gravityStr *= Configuration::gravityFallMultiplier;
            entity->movementVec.y -= gravityStr * deltaTime;
        }
        entity->onGround = false;

        limitEntitySpeed(entity);

        entity->previousPos = entity->pos();

        // Move in small steps. If entity moves too deep into a tile at once, floors get mistaken for walls and it falls through
        float distance = std::max(std::abs(entity->movementVec.x * entity->speedModifier), std::abs(entity->movementVec.y)) * deltaTime;
        int steps = std::max((int)std::ceil(distance / (Tile::SIZE * maxStepInTiles)), 1);
        float stepTime = deltaTime / (float)steps;

        for (int i = 0; i < steps; i++) {
            // movementVec is read again every step, since collision clears it
            float dx = entity->movementVec.x * entity->speedModifier * stepTime;
            float dy = entity->movementVec.y * stepTime;

            resolveCollision(entity, dx, dy);

            if (entity->pos().y + dy < -1) {
                entity->moveTo(entity->pos().x + dx, -1);
            } else {
                entity->moveTo(entity->pos().x + dx, entity->pos().y + dy);
            }
        }
    }
}

void PhysicsEngine::resolveCollision(Entity* entity, float& dx, float& dy) {

    int minX, minY, maxX, maxY;
    if (dx > 0){
        minX = (int)std::floor(entity->collisionBB.minX / Tile::SIZE);
        maxX = (int)std::floor((entity->collisionBB.maxX + dx) / Tile::SIZE);
    } else {
        minX = (int)std::floor((entity->collisionBB.minX + dx) / Tile::SIZE);
        maxX = (int)std::floor(entity->collisionBB.maxX / Tile::SIZE);
    }

    if (dy > 0){
        maxY = (int)std::floor(entity->collisionBB.minY / Tile::SIZE);
        minY = (int)std::floor((entity->collisionBB.maxY + dy) / Tile::SIZE);
    } else {
        maxY = (int)std::floor((entity->collisionBB.minY + dy) / Tile::SIZE);
        minY = (int)std::floor(entity->collisionBB.maxY / Tile::SIZE);
    }

    // Row 0 is at the top of the level, while world y grows upwards
    int zeroRow = rowCount - 1 - Tile::ROWS_BELOW_ZERO; // The one right above y = 0
    minY = std::max(zeroRow - minY, 0);
    maxY = std::min(zeroRow - maxY, rowCount - 1);
    minX = std::max(minX, 0);
    maxX = std::min(maxX, columnCount - 1);

    // X pass
    AxisAlignedBB bbX = entity->collisionBB;
    bbX.translate({dx, 0.0f});
    for (int i = minY; i <= maxY; i++) {
        for (int j = minX; j <= maxX; j++) {
            AxisAlignedBB &box = terrainTiles[i][j].collisionBox;
            if (!box.intersects(bbX)) continue;
            float xDiff = (box.getWidth() + bbX.getWidth())
                          - std::max(bbX.maxX - box.minX, box.maxX - bbX.minX);
            float yDiff = (box.getHeight() + bbX.getHeight())
                          - std::max(bbX.maxY - box.minY, box.maxY - bbX.minY);
            if (xDiff >= yDiff) continue; // floor/ceiling — defer to Y pass
            float sign = (bbX.getCenter().x >= box.getCenter().x) ? 1.0f : -1.0f;
            float correction = sign * (xDiff - eps);
            bbX.translate({correction, 0.0f});
            dx += correction;
            entity->movementVec.x = 0.0f;
        }
    }

    // Y pass
    AxisAlignedBB bbY = bbX;
    bbY.translate({0.0f, dy});
    for (int i = minY; i <= maxY; i++) {
        for (int j = minX; j <= maxX; j++) {
            AxisAlignedBB &box = terrainTiles[i][j].collisionBox;
            if (!box.intersects(bbY)) continue;
            float xDiff = (box.getWidth() + bbY.getWidth())
                          - std::max(bbY.maxX - box.minX, box.maxX - bbY.minX);
            float yDiff = (box.getHeight() + bbY.getHeight())
                          - std::max(bbY.maxY - box.minY, box.maxY - bbY.minY);
            if (xDiff < yDiff) continue; // wall — already handled by X pass
            float sign = (bbY.getCenter().y >= box.getCenter().y) ? 1.0f : -1.0f;
            float correction = sign * (yDiff - eps);
            bbY.translate({0.0f, correction});
            dy += correction;
            entity->movementVec.y = 0.0f;
            if (correction > 0.0f)
                entity->onGround = true;
        }
    }

}

void PhysicsEngine::registerEntity(Entity *entity) {
    physicsEntities.push_back(entity);
}

void PhysicsEngine::removeEntity(Entity *entity) {
    for (size_t i=0; i < physicsEntities.size(); i++) {
        if (physicsEntities[i] == entity){
            physicsEntities.erase(physicsEntities.begin() + (int)i);
            return;
        }
    }
    assert(false);
}

void PhysicsEngine::registerTerrainTiles(std::vector<std::vector<TileInstance>>& terrainTiles_) {
    this->terrainTiles = terrainTiles_;

    rowCount = (int)terrainTiles.size();
    columnCount = rowCount > 0 ? (int)terrainTiles[0].size() : 0;

    terrainCollisionBoxes.clear();
    terrainCollisionBoxes.reserve(1024);
    for (auto &tileRows : terrainTiles_) {
        for (TileInstance& tile : tileRows) {
            if (tile.hasCollisionBox || tile.hasHurtBox)
                terrainCollisionBoxes.emplace_back(tile.collisionBox);
        }
    }
}

const std::vector<AxisAlignedBB> &PhysicsEngine::getCollisionBoxes() const {
    return terrainCollisionBoxes;
}

void PhysicsEngine::deleteAllCollisionBoxes() {
    terrainCollisionBoxes.clear();
}

void PhysicsEngine::limitEntitySpeed(Entity *entity) {
    if (entity->movementVec.y < -Configuration::maxYSpeed)
        entity->movementVec.y = -Configuration::maxYSpeed;
    if (entity->movementVec.y > Configuration::maxYSpeed)
        entity->movementVec.y = Configuration::maxYSpeed;
    if (entity->movementVec.x < -Configuration::maxXSpeed)
        entity->movementVec.x = -Configuration::maxXSpeed;
    if (entity->movementVec.x > Configuration::maxXSpeed)
        entity->movementVec.x = Configuration::maxXSpeed;
}
//
// Created by Alienso on 1.8.2024.
//

#include "Level.h"
#include "reference/Reference.h"
#include "reference/Global.h"


Level::Level(const char* basePath) : Level(LevelLoader::load(basePath)) {

}

Level::Level(LevelData levelData) :
    bounds(levelData.bounds),
    backgroundParallax(levelData.backgroundParallax.textures, levelData.backgroundParallax.speedModifiers, levelData.backgroundParallax.repeatsVertically),
    foregroundParallax(levelData.foregroundParallax.textures, levelData.foregroundParallax.speedModifiers, levelData.foregroundParallax.repeatsVertically),
    rooms(std::move(levelData.rooms)) {

    createSprites(levelData.backgroundSprites, backgroundSprites);
    createTileSprites(levelData.tilePositions);
    createSprites(levelData.foregroundSprites, foregroundSprites);

    Global::physicsEngine->registerTerrainTiles(levelData.tiles);

    if (levelData.playerStart)
        Global::player->moveTo(levelData.playerStart->x, levelData.playerStart->y);
}

Level::~Level() {
    Global::physicsEngine->deleteAllCollisionBoxes();

    //TODO maybe delete all except player?
    for (const Room& room : rooms)
        for (const Wave& wave : room.waves)
            for (const EntitySpawn& spawn : wave.spawns)
                Global::entityManger->scheduleDeSpawn(spawn.entity, 0.0f);
    currentRoomIndex = 0;
    rooms.clear();
}

void Level::createSprites(const std::vector<LevelSprite>& sprites, std::vector<SpriteInstanced>& result) {
    result.reserve(sprites.size());

    for (size_t i = 0; i < sprites.size();) {
        const LevelSprite& first = sprites[i];
        std::vector<glm::fvec2> positions;
        for (; i < sprites.size() && sprites[i].texture == first.texture && sprites[i].size == first.size; i++)
            positions.push_back(sprites[i].pos);

        result.emplace_back();
        result.back().initialize(first.texture, positions, first.size * 0.5f);
    }
}

void Level::createTileSprites(std::vector<TilePositions>& tilePositions) {
    tileSprites.reserve(tilePositions.size());
    for (TilePositions& entry : tilePositions) {
        tileSprites.emplace_back();
        tileSprites.back().initialize(entry.tile->texture, entry.positions, entry.tile->scale * Tile::SIZE * 0.5f);
    }
}

void Level::onRenderBackground() {
    backgroundParallax.onRender(getParallaxOffset());
    for (auto& sprite : backgroundSprites)
        sprite.onRender();
    for (auto& sprite : tileSprites)
        sprite.onRender();
}

void Level::onRenderForeground() {
    for (auto& sprite : foregroundSprites)
        sprite.onRender();
    foregroundParallax.onRender(getParallaxOffset());
}

glm::vec2 Level::getParallaxOffset() const {
    glm::vec2 offset = Global::camera->getOffset();
    if (bounds)
        offset.y -= bounds->minY + 1.0f; //When camera is at the lowest position, bottom of the texture is at the bottom of the screen
    return offset;
}

void Level::onUpdate(float deltaTime) {
    checkTriggers();
    Room& currentRoom = getCurrentRoom();
    currentRoom.onUpdate(deltaTime);
}

void Level::checkTriggers() {
    for (size_t i = 0; i < rooms.size(); i++) {
        if (getCurrentRoom().isLocked() && i != currentRoomIndex)
            continue;
        if (rooms[i].checkTriggers(Global::player->collisionBB))
            currentRoomIndex = i;
    }
}

void Level::increaseScore(unsigned int amount, float scoreMultiplier) {
    score += amount * Global::player->getCurrentRhythmMultiplier()->scoreMultiplier * scoreMultiplier;
}

const std::vector<Room>& Level::getRooms() const {
    return rooms;
}

Room &Level::getCurrentRoom() {
    return rooms[currentRoomIndex];
}

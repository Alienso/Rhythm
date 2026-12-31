//
// Created by Alienso on 17.5.2025.
//

#include "LevelLoader.h"
#include "reference/Global.h"
#include "manager/EntityRegistry.h"

#include <nlohmann/json.hpp>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <unordered_map>

static constexpr float pixelsPerTile = 32.0f; //Sprites are drawn at the same pixel density as tiles

LevelData LevelLoader::load(const std::string& basePath) {
    const std::string levelPath = basePath + "level.json";
    nlohmann::json level = readJson(levelPath);
    LevelData levelData;

    if (level.contains("backgroundParallax"))
        levelData.backgroundParallax = loadParallax(basePath + level.at("backgroundParallax").get<std::string>());
    if (level.contains("backgroundSprites"))
        levelData.backgroundSprites = loadSprites(basePath + level.at("backgroundSprites").get<std::string>());

    loadGeometry(basePath + level.at("geometry").get<std::string>(), levelData);
    if (level.contains("bounds"))
        levelData.bounds = readBounds(level.at("bounds"), levelPath);
    if (level.contains("playerStart")) {
        const nlohmann::json& start = level.at("playerStart");
        levelData.playerStart = glm::vec2(start.at("posX").get<float>(), start.at("posY").get<float>());
    }

    if (level.contains("foregroundSprites"))
        levelData.foregroundSprites = loadSprites(basePath + level.at("foregroundSprites").get<std::string>());
    if (level.contains("foregroundParallax"))
        levelData.foregroundParallax = loadParallax(basePath + level.at("foregroundParallax").get<std::string>());

    //TODO entities

    for (const auto& roomPath : level.at("rooms"))
        levelData.rooms.push_back(loadRoom(basePath + roomPath.get<std::string>()));

    return levelData;
}

nlohmann::json LevelLoader::readJson(const std::string& path) {
    std::ifstream inputFile(path);
    if (!inputFile.is_open()) {
        std::cerr << "Could not open file: " << path << '\n';
        exit(1);
    }
    return nlohmann::json::parse(inputFile);
}

//Decorations are not essential, so a wrong id only leaves out that one instead of closing the game
Texture* LevelLoader::readTexture(const nlohmann::json& json, const char* key, const std::string& path) {
    const nlohmann::json& id = json.at(key);
    Texture* texture = id.is_number_unsigned() ? Global::textureManager->findAsset(id.get<unsigned int>()) : nullptr;
    if (texture == nullptr)
        std::cerr << path << ": skipping " << id << ", there is no texture with that id\n";
    return texture;
}

ParallaxData LevelLoader::loadParallax(const std::string& path) {
    ParallaxData parallax;
    for (const auto& layerJson : readJson(path)) {
        Texture* texture = readTexture(layerJson, "texture", path);
        if (texture == nullptr)
            continue;
        parallax.textures.push_back(texture);
        parallax.speedModifiers.push_back(layerJson.at("speed").get<float>());
        parallax.repeatsVertically.push_back(layerJson.value("repeatY", false));
    }
    return parallax;
}

std::vector<LevelSprite> LevelLoader::loadSprites(const std::string& path) {
    std::vector<LevelSprite> sprites;
    for (const auto& spriteJson : readJson(path)) {
        Texture* texture = readTexture(spriteJson, "id", path);
        if (texture == nullptr)
            continue;
        glm::vec2 pos = {spriteJson.at("posX").get<float>(), spriteJson.at("posY").get<float>()};
        glm::vec2 size = glm::vec2(texture->width, texture->height) / pixelsPerTile * Tile::SIZE * spriteJson.value("scale", 1.0f);
        sprites.push_back({texture, pos, size});
    }
    return sprites;
}

void LevelLoader::loadGeometry(const std::string& path, LevelData& levelData) {
    std::ifstream inputFile(path);
    if (!inputFile.is_open()) {
        std::cerr << "Could not open file: " << path << '\n';
        exit(1);
    }

    //Number of rows has to be known before positions are calculated, since the last row is always at the bottom of the level
    std::vector<std::vector<Tile*>> grid;
    size_t columnCount = 0;
    std::string line;
    while (std::getline(inputFile, line)) {
        std::vector<Tile*> row;
        size_t startIndex = 0, endIndex;
        while ((endIndex = line.find(';', startIndex)) != std::string::npos) {
            if (endIndex == startIndex) // There is no tile at this position (;;)
                row.push_back(Tiles::BLANK);
            else
                row.push_back(Global::tileManager->getAsset(std::stoi(line.substr(startIndex, endIndex - startIndex))));
            startIndex = endIndex + 1;
        }
        if (row.empty())
            continue;
        columnCount = std::max(columnCount, row.size());
        grid.push_back(row);
    }

    std::unordered_map<Tile*, size_t> positionIndices;
    const int rowCount = (int)grid.size();

    for (int i = 0; i < rowCount; i++) {
        grid[i].resize(columnCount, Tiles::BLANK);
        levelData.tiles.emplace_back();
        levelData.tiles[i].reserve(columnCount);

        for (int j = 0; j < (int)columnCount; j++) {
            Tile* tile = grid[i][j];
            glm::vec2 cell = {j, rowCount - 1 - i - Tile::ROWS_BELOW_ZERO}; //Bottom left corner, in tiles

            //Vertical offset is only for the texture. Collision box always starts at the bottom of the cell
            levelData.tiles[i].emplace_back(tile, glm::vec2{cell.x, cell.y - tile->offset.y}, glm::vec2{Tile::SIZE, Tile::SIZE});

            if (tile == Tiles::BLANK)
                continue;
            auto [it, isNew] = positionIndices.try_emplace(tile, levelData.tilePositions.size());
            if (isNew)
                levelData.tilePositions.emplace_back(tile);
            levelData.tilePositions[it->second].positions.push_back((cell + 0.5f + tile->offset) * Tile::SIZE);
        }
    }
}

//Bounds are written in tiles. Row 0 is the last line of the geometry file and rows are counted upwards, so they stay the same if the level gets taller.
//The last column and row are included. They can also be outside the geometry, e.g. left = -3
AxisAlignedBB LevelLoader::readBounds(const nlohmann::json& json, const std::string& path) {
    int left = json.at("left").get<int>();
    int right = json.at("right").get<int>();
    int top = json.at("top").get<int>();
    int bottom = json.at("bottom").get<int>();
    if (left > right || bottom > top) {
        std::cerr << path << ": bounds need left <= right and bottom <= top\n";
        exit(1);
    }

    return {(float)left * Tile::SIZE, (float)(bottom - Tile::ROWS_BELOW_ZERO) * Tile::SIZE,
            (float)(right + 1) * Tile::SIZE, (float)(top + 1 - Tile::ROWS_BELOW_ZERO) * Tile::SIZE};
}

Room LevelLoader::loadRoom(const std::string& path) {
    nlohmann::json roomJson = readJson(path);
    Room room;

    //Hallways and similar rooms have no bounds or waves
    if (roomJson.contains("bounds"))
        room.bounds = readBounds(roomJson["bounds"], path);

    for (const auto& triggerJson : roomJson.value("triggers", nlohmann::json::array())) {
        Trigger trigger;
        trigger.bounds = readBounds(triggerJson.at("bounds"), path);
        for (const auto& actionJson : triggerJson.at("actions"))
            trigger.actions.push_back(TriggerActions::create(actionJson));
        room.triggers.push_back(trigger);
    }

    for (const auto& waveJson : roomJson.value("waves", nlohmann::json::array())) {
        float spawnDelay = waveJson.at("spawnDelay").get<float>();
        int minEnemiesAliveForNext = waveJson.at("minEnemiesAliveForNext").get<int>();
        std::vector<EntitySpawn> spawns;

        for (const auto& spawnJson : waveJson.at("spawns")) {
            float posX = spawnJson.at("posX").get<float>();
            float posY = spawnJson.at("posY").get<float>();
            int entityId = spawnJson.at("entityId").get<int>();
            float waveSpawnDelay = spawnJson.at("spawnDelay").get<float>();

            EntityLiving* entity = EntityRegistry::getInstance(entityId, {posX, posY});

            spawns.emplace_back(glm::vec2(posX, posY), entity, waveSpawnDelay);
        }

        room.waves.emplace_back(spawnDelay, minEnemiesAliveForNext, spawns);
    }
    return room;
}

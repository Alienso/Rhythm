//
// Created by Alienso on 17.5.2025.
//

#ifndef RHYTHM_LEVELLOADER_H
#define RHYTHM_LEVELLOADER_H

#include "Tile.h"
#include "Room.h"

#include <nlohmann/json_fwd.hpp>
#include <optional>
#include <string>
#include <vector>

struct ParallaxData {
    std::vector<Texture*> textures; //From the farthest to the nearest
    std::vector<float> speedModifiers; //Relative to tiles
    std::vector<bool> repeatsVertically;
};

//Decoration. It can be of any size and at any position, since it is not part of the grid and has no collision
struct LevelSprite {
    Texture* texture;
    glm::vec2 pos; //Center
    glm::vec2 size;
};

struct LevelData {
    std::optional<AxisAlignedBB> bounds; //In world units
    std::optional<glm::vec2> playerStart;

    ParallaxData backgroundParallax;
    std::vector<LevelSprite> backgroundSprites;
    std::vector<std::vector<TileInstance>> tiles; //Used for collisions. First row is at the top, all rows have the same length
    std::vector<TilePositions> tilePositions; //Used for rendering, one for each type of tile
    std::vector<LevelSprite> foregroundSprites;
    ParallaxData foregroundParallax;

    std::vector<Room> rooms;
};


class LevelLoader {
public:
    static LevelData load(const std::string& basePath);

private:
    static nlohmann::json readJson(const std::string& path);
    static Texture* readTexture(const nlohmann::json& json, const char* key, const std::string& path);

    static ParallaxData loadParallax(const std::string& path);
    static std::vector<LevelSprite> loadSprites(const std::string& path);
    static void loadGeometry(const std::string& path, LevelData& levelData);
    static AxisAlignedBB readBounds(const nlohmann::json& json, const std::string& path);
    static Room loadRoom(const std::string& path);
};


#endif //RHYTHM_LEVELLOADER_H

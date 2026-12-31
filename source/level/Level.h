//
// Created by Alienso on 1.8.2024.
//

#ifndef RHYTHM_LEVEL_H
#define RHYTHM_LEVEL_H


#include "render/sprite/Sprite.h"
#include "reference/Reference.h"
#include "render/ParallaxTexture.h"
#include "render/sprite/SpriteInstanced.h"
#include "Tile.h"
#include "Room.h"
#include "LevelLoader.h"

class Level {
public:
    explicit Level(const char* basePath);
    ~Level();

    void onRenderBackground();
    void onRenderForeground();
    void onUpdate(float deltaTime);

    Room& getCurrentRoom();
    [[nodiscard]] const std::vector<Room>& getRooms() const;
    static void increaseScore(unsigned int amount, float scoreMultiplier);

    std::optional<AxisAlignedBB> bounds; //Limits the camera everywhere outside the current room

    static inline int score = 0;

private:
    ParallaxTexture backgroundParallax;
    std::vector<SpriteInstanced> backgroundSprites;
    std::vector<SpriteInstanced> tileSprites;
    std::vector<SpriteInstanced> foregroundSprites;
    ParallaxTexture foregroundParallax;

    unsigned int currentRoomIndex = 0;
    std::vector<Room> rooms;

private:
    explicit Level(LevelData levelData);

    [[nodiscard]] glm::vec2 getParallaxOffset() const;

    static void createSprites(const std::vector<LevelSprite>& sprites, std::vector<SpriteInstanced>& result);
    void checkTriggers();
    void createTileSprites(std::vector<TilePositions>& tilePositions);

};


#endif //RHYTHM_LEVEL_H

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

class Level {
public:
    explicit Level(const char* basePath);
    ~Level();

    void onRender();
    void onUpdate(float deltaTime);

    Room& getCurrentRoom();
    static void increaseScore(unsigned int amount, float scoreMultiplier);

    static inline int score = 0;
    float tileScale = 1.0;
    ParallaxTexture background {
        {
            Textures::PARALLAX_SKY,
            Textures::PARALLAX_FAR_CLOUDS,
            Textures::PARALLAX_NEAR_CLOUDS,
            Textures::PARALLAX_FAR_MOUNTAINS,
            Textures::PARALLAX_MOUNTAINS,
            Textures::PARALLAX_TREES
        },
        {
            0.1f, 0.3f, 0.5f, 0.6f, 0.6f, 1.0f
        }
    }; //TODO this should be a parameter

private:
    std::vector<SpriteInstanced> tileSprites;
    unsigned int currentRoomIndex = 0;
    std::vector<Room> rooms;

private:
    void loadTiles(std::string& path);

};


#endif //RHYTHM_LEVEL_H

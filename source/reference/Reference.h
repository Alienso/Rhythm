//
// Created by Alienso on 3.8.2024.
//

#include "manager/AssetManager.h"

#ifndef RHYTHM_ASSETS_H
#define RHYTHM_ASSETS_H

#include "render/Texture.h"
#include "render/Shader.h"
#include "sound/Sound.h"
#include "render/sprite/Particle.h"
#include "level/Tile.h"
#include "weapon/WeaponBase.h"
#include "weapon/MeleeWeapon.h"

class Textures{
public:
    static inline Texture* BLANK;
    static inline Texture* BACKGROUND;
    static inline Texture* PARALLAX_SKY;
    static inline Texture* PARALLAX_FAR_CLOUDS;
    static inline Texture* PARALLAX_NEAR_CLOUDS;
    static inline Texture* PARALLAX_FAR_MOUNTAINS;
    static inline Texture* PARALLAX_MOUNTAINS;
    static inline Texture* PARALLAX_TREES;
    static inline Texture* INFERNO_SKY;
    static inline Texture* INFERNO_FAR_CITY;
    static inline Texture* INFERNO_HELL_GATE;
    static inline Texture* INFERNO_RUINS;
    static inline Texture* INFERNO_EMBERS;
    static inline Texture* INFERNO_HAZE;
    static inline Texture* PLAYER;
    static inline Texture* CURSOR;
    static inline Texture* BEAT_RING;
    static inline Texture* PISTOL;
    static inline Texture* SHOTGUN;
    static inline Texture* CLEAVER;
    static inline Texture* MIST;
    static inline Texture* MULTIPLIER_FRAME;
    static inline Texture* FLAME_CIRCLE;
    static inline Texture* PARTICLE_TRACER;
    static inline Texture* PARTICLE_MUZZLE_FLASH;
    static inline Texture* PARTICLE_IMPACT;
    static inline Texture* NIGHTMARE;
    static inline Texture* COLLISION_BOX;

    static inline Texture* BRICK_TILE;
    static inline Texture* METAL_SLAB_TILE;
    static inline Texture* HELL_BRICK_TILE;
    static inline Texture* HELL_BRICK_CRACKED_TILE;
    static inline Texture* HELL_BRICK_EMBER_TILE;
    static inline Texture* HELL_FLOOR_TILE;
    static inline Texture* IRON_GRATE_TILE;
    static inline Texture* PILLAR_BASE_TILE;
    static inline Texture* PILLAR_MID_TILE;
    static inline Texture* PILLAR_TOP_TILE;
};

class Shaders{
public:
    static inline Shader* SPRITE;
    static inline Shader* SPRITE_STATIC;
    static inline Shader* SPRITE_INSTANCED;
    static inline Shader* TEXTURE;
    static inline Shader* TEXTURE_MONO;
    static inline Shader* TEXTURE_PARALLAX;
};

class Sounds{
public:
    static inline Sound* BEAT;
    static inline Sound* BEAT_MISS;
    static inline Sound* MTYN;
    static inline Sound* DISSOLUTION;
    static inline Sound* DEVASTATION;
    static inline Sound* REVOLVER_SHOOT;
    static inline Sound* REVOLVER_SHOOT_WEAK;
    static inline Sound* SLASH_1;
    static inline Sound* RELOAD_START;
    static inline Sound* RELOAD_CUE;
    static inline Sound* RELOAD_END;
};

class Particles{
public:
    static inline Particle* TRACER;
    static inline Particle* MUZZLE_FLASH;
    static inline Particle* IMPACT;
};

class Tiles{
public:
    static inline Tile* BLANK;
    static inline Tile* BRICK;
    static inline Tile* METAL_SLAB;
    static inline Tile* HELL_BRICK;
    static inline Tile* HELL_BRICK_CRACKED;
    static inline Tile* HELL_BRICK_EMBER;
    static inline Tile* HELL_FLOOR;
    static inline Tile* IRON_GRATE;
    static inline Tile* PILLAR_BASE;
    static inline Tile* PILLAR_MID;
    static inline Tile* PILLAR_TOP;
};

class Weapons{
public:
    static inline WeaponBase* PISTOL;
    static inline WeaponBase* SHOTGUN;
    static inline MeleeWeapon* CLEAVER;
};

class Entities{
public:
    static inline int NIGHTMARE = 500;
};

#endif //RHYTHM_ASSETS_H
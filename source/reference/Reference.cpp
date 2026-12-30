//
// Created by Alienso on 3.8.2024.
//

#include "Rhythm.h"
#include "Reference.h"
#include "weapon/PistolWeapon.h"
#include "weapon/ShotgunWeapon.h"
#include "glad/glad.h"

static void initTextures(AssetManager<Texture>& textureManager) {
    Textures::BLANK = textureManager.createAsset(100, "resource/texture/blank.png", GL_RGBA);
    Textures::BACKGROUND = textureManager.createAsset(101, "resource/texture/background/SpaceBackgroundHD.png", GL_RGBA);
    Textures::PARALLAX_SKY = textureManager.createAsset(102, "resource/texture/background/ParallaxMountain/sky.png", GL_RGBA);
    Textures::PARALLAX_FAR_CLOUDS = textureManager.createAsset(103, "resource/texture/background/ParallaxMountain/far-clouds.png", GL_RGBA);
    Textures::PARALLAX_NEAR_CLOUDS = textureManager.createAsset(104, "resource/texture/background/ParallaxMountain/near-clouds.png", GL_RGBA);
    Textures::PARALLAX_FAR_MOUNTAINS = textureManager.createAsset(105, "resource/texture/background/ParallaxMountain/far-mountains.png", GL_RGBA);
    Textures::PARALLAX_MOUNTAINS = textureManager.createAsset(106, "resource/texture/background/ParallaxMountain/mountains.png", GL_RGBA);
    Textures::PARALLAX_TREES = textureManager.createAsset(107, "resource/texture/background/ParallaxMountain/trees.png", GL_RGBA);

    Textures::PLAYER = textureManager.createAsset(302, "resource/texture/character/Penitent/Penitent_layered.png", GL_RGBA);
    Textures::NIGHTMARE = textureManager.createAsset(303, "resource/texture/entity/Nightmare.png", GL_RGBA);

    Textures::CURSOR = textureManager.createAsset(504, "resource/texture/ui/cursor_white.png", GL_RGBA);
    Textures::MULTIPLIER_FRAME = textureManager.createAsset(505, "resource/texture/ui/multiplier_frame.png", GL_RGBA);
    Textures::COLLISION_BOX = textureManager.createAsset(506, "resource/texture/ui/collision_box.png", GL_RGBA);

    Textures::PISTOL = textureManager.createAsset(607, "resource/texture/weapon/held/revolver.png", GL_RGBA);
    Textures::SHOTGUN = textureManager.createAsset(608, "resource/texture/weapon/held/shotgun.png", GL_RGBA);
    Textures::CLEAVER = textureManager.createAsset(609, "resource/texture/weapon/held/soul_cleaver.png", GL_RGBA);

    Textures::MIST = textureManager.createAsset(710, "resource/texture/particle/mist64.png", GL_RGBA);
    Textures::PARTICLE_TRACER = textureManager.createAsset(711, "resource/texture/particle/tracer_ember.png", GL_RGBA);
    Textures::PARTICLE_MUZZLE_FLASH = textureManager.createAsset(712, "resource/texture/particle/muzzle_flash.png", GL_RGBA);
    Textures::PARTICLE_IMPACT = textureManager.createAsset(713, "resource/texture/particle/impact_spark.png", GL_RGBA);
    Textures::FLAME_CIRCLE = textureManager.createAsset(714, "resource/texture/particle/flame_circle.png", GL_RGBA);

    Textures::BRICK_TILE = textureManager.createAsset(915, "resource/texture/tile/stone_brick.png", GL_RGBA);
    Textures::METAL_SLAB_TILE = textureManager.createAsset(916, "resource/texture/tile/metal_slab.png", GL_RGBA);
}

static void initShaders(AssetManager<Shader>& shaderManager) {
    Shaders::SPRITE = shaderManager.createAsset("shader/sprite.vs", "shader/sprite.fs");
    Shaders::SPRITE_STATIC = shaderManager.createAsset("shader/sprite_static.vs", "shader/sprite.fs");
    Shaders::SPRITE_INSTANCED = shaderManager.createAsset("shader/sprite_instanced.vs", "shader/sprite.fs");
    Shaders::TEXTURE = shaderManager.createAsset("shader/texture.vs", "shader/texture.fs");
    Shaders::TEXTURE_MONO = shaderManager.createAsset("shader/texture.vs", "shader/texture_mono.fs");
    Shaders::TEXTURE_PARALLAX = shaderManager.createAsset("shader/texture_parallax.vs", "shader/texture.fs");
}

static void initSounds(AssetManager<Sound>& soundManager){
    Sounds::BEAT = soundManager.createAsset("resource/sound/effect/beat_drum.wav");
    Sounds::BEAT_MISS = soundManager.createAsset("resource/sound/effect/beat_miss.wav");
    Sounds::MTYN = soundManager.createAsset("resource/sound/music/More_Than_You_Know.wav", 123, 18000);
    Sounds::DISSOLUTION = soundManager.createAsset("resource/sound/music/dissolution.wav", 140, 2000);
    Sounds::DEVASTATION = soundManager.createAsset("resource/sound/music/Devastation.wav", 130, 0);
    Sounds::REVOLVER_SHOOT = soundManager.createAsset("resource/sound/effect/pistol_gunshot2.wav");
    Sounds::REVOLVER_SHOOT_WEAK = soundManager.createAsset("resource/sound/effect/pistol_weak2.wav");
    Sounds::SLASH_1 = soundManager.createAsset("resource/sound/effect/slash_1.wav");
    Sounds::RELOAD_START = soundManager.createAsset("resource/sound/effect/pistol_start_reload.wav");
    Sounds::RELOAD_CUE = soundManager.createAsset("resource/sound/effect/reload_cue.wav");
    Sounds::RELOAD_END = soundManager.createAsset("resource/sound/effect/pistol_end_reload.wav");
}

static void initParticles() {
    AffineTransformations tracer({0,0}, {0.05,0.05}, 0);
    Particles::TRACER = new Particle(Textures::PARTICLE_TRACER, 5, tracer, 0.1);
    AffineTransformations flash({0,0}, {0.06,0.06}, 0);
    Particles::MUZZLE_FLASH = new Particle(Textures::PARTICLE_MUZZLE_FLASH, 5, flash, 0.1);
    AffineTransformations impact({0,0}, {0.05,0.05}, 0);
    Particles::IMPACT = new Particle(Textures::PARTICLE_IMPACT, 6, impact, 0.2);
}

static void initTiles(AssetManager<Tile>& tileManager){
    Tiles::BLANK = tileManager.createAsset(0, Textures::BLANK, false, false);
    Tiles::BRICK = tileManager.createAsset(500, Textures::BRICK_TILE);
    Tiles::METAL_SLAB = tileManager.createAsset(501, Textures::METAL_SLAB_TILE, true, false, glm::vec2{0, -0.3}, glm::vec2{1, 0.4545}); //TODO feels like this offset is affected by scale
}

//TODO cleanup this weapons and particles
// Maybe create weapon manager and particle manager?
void Rhythm::initWeapons(){
    Weapons::PISTOL = new PistolWeapon();
    Weapons::SHOTGUN = new ShotgunWeapon();
    Weapons::CLEAVER = new MeleeWeapon(Textures::CLEAVER);
}

void Rhythm::initAssets(){
    initTextures(textureManager);
    initShaders(shaderManager);
    initSounds(soundManager);
    initParticles();
    initTiles(tileManager);
}
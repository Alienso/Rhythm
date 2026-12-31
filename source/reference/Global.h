//
// Created by Alienso on 1.8.2024.
//

#ifndef RHYTHM_GLOBAL_H
#define RHYTHM_GLOBAL_H

#include "Reference.h"
#include "entity/Player.h"
#include "sound/SoundEngine.h"
#include "manager/ParticleManager.h"
#include "physics/PhysicsEngine.h"
#include "manager/EntityManager.h"
#include "Camera.h"
#include "level/Level.h"
#include "render/ui/Crosshair.h"

class Global{
public:
    static void init(){}

    static inline Player* player = nullptr;
    static inline Crosshair* crosshair = nullptr;
    static inline Camera* camera = nullptr;
    static inline Level* currentLevel = nullptr;

    static inline AssetManager<Texture>* textureManager = nullptr;
    static inline AssetManager<Tile>* tileManager = nullptr;
    static inline EntityManager* entityManger = nullptr;
    static inline PhysicsEngine* physicsEngine = nullptr;
    static inline SoundEngine* soundEngine = nullptr;
    static inline ParticleManager* particleManager = nullptr;
};

#endif //RHYTHM_GLOBAL_H

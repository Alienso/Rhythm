//
// Created by Alienso on 24.8.2024.
//

#ifndef RHYTHM_ENTITYLIVING_H
#define RHYTHM_ENTITYLIVING_H


#include "Entity.h"
#include "entity/ai/AiTaskBase.h"
#include "render/sprite/SpriteStates.h"
#include "sound/BeatOffsetType.h"

#include <array>

static constexpr unsigned int NO_STATE = ~0u; //There is no animation for this

class EntityLiving : public Entity {

public:
    explicit EntityLiving(Texture *texture);
    EntityLiving(Texture *texture, glm::vec2 pos);
    ~EntityLiving() override;

    void onUpdate(float deltaTime) override;
    //Returns false if entity ignored the hit
    bool damage(int amount, BeatOffsetType* beatOffset, bool ignoreInvincibility = false); //TODO maybe use global object for this beatOffset?
    //Sign is the direction
    void knockback(float strength);
    void playCommonState(CommonEntityStates state);

    bool isAlive = true;
protected:
    std::vector<AiTaskBase*> aiTasks;
    AiTaskBase* currentTask = nullptr;
    unsigned int commonStates[STATE_COUNT] = {NO_STATE, NO_STATE, NO_STATE, NO_STATE}; //Indexed by CommonEntityStates
    int health = 20;
    unsigned int scoreValue = 200;
    float invincibilityTime = 0;
    float flashTime = 0;
    float staggerTime = 0; //AI is paused while this lasts
    bool staggerImmune = false; //Hits don't push this entity back or interrupt its AI
    float despawnTime = 0;

protected:
    void updateAiTasks(float deltaTime);

};


#endif //RHYTHM_ENTITYLIVING_H

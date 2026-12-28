#ifndef RHYTHM_MELEEWEAPON_H
#define RHYTHM_MELEEWEAPON_H


#include "render/sprite/Sprite.h"
#include "sound/BeatOffsetType.h"

#include <vector>

class EntityLiving;

/**
 * Blade and its trail, drawn over the player's slash animation. Frames of the two match one to one.
 * Frames are 96x96, with the center of the player's frame in the middle.
 */
class MeleeWeapon {
public:
    explicit MeleeWeapon(Texture* texture);

    static constexpr unsigned int frameCount = 7;

    void startSwing(BeatOffsetType* beatOffset, float facing);
    void cancelSwing();
    void onUpdate(const glm::vec2& playerPos);
    void onRender() const;

    [[nodiscard]] bool isSwinging() const;
    [[nodiscard]] float getSwingDuration() const;

private:
    Sprite sprite;
    BeatOffsetType* beatOffset = nullptr;
    float facing = 1.0f;
    bool swinging = false;
    std::vector<EntityLiving*> alreadyHit; //Every entity can be hit only once per swing

    int damage = 15;
    float swingDuration = 0.35f;
    glm::vec2 reach = {0.2f, 0.13f}; //In front of the player, and above/below him
    float knockback = 3.0f;
    float comboPointsIncrease = 25.0f;
    float hitStop = 0.06f;
    unsigned int firstHitFrame = 2;
    unsigned int lastHitFrame = 4;

    void hitEntities(const glm::vec2& playerPos);
};


#endif //RHYTHM_MELEEWEAPON_H

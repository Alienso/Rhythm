//
// Created by Alienso on 22.3.2025.
//

#ifndef RHYTHM_WEAPONBASE_H
#define RHYTHM_WEAPONBASE_H


#include "render/sprite/Sprite.h"
#include "sound/Sound.h"
#include "sound/BeatOffsetType.h"

/**
 * Gun together with the arms that hold it. It is drawn over the player and rotates around his shoulder.
 * Every weapon has its own sheet of 48x48 frames with the shoulder in the center. Rows are WeaponStates
 */
class WeaponBase {
public:
    enum WeaponStates{
        WEAPON_IDLE, WEAPON_FIRE, WEAPON_RELOAD, WEAPON_STATE_COUNT
    };

    virtual ~WeaponBase();

    virtual void onUpdate(float deltaTime, const glm::vec2& shoulderPos);
    virtual void onRender() const;
    virtual void onAttack(BeatOffsetType* beatOffset);

    void onReloadPressed(); //Starts the reload. Second press on the next beat finishes it immediately, otherwise it takes a beat longer
    void onUnequip();

    [[nodiscard]] virtual Sound* getShootSound() const = 0;
    [[nodiscard]] bool canAttack() const;
    [[nodiscard]] bool isReloading() const;
    [[nodiscard]] unsigned int getAmmo() const;
    [[nodiscard]] unsigned int getMagazineSize() const;

protected:
    WeaponBase(Texture* texture, unsigned int magazineSize);

    float attackCD = 0.0;
    float baseAttackCD = 0.2f;
    float comboPointsIncrease = 20.0f;
    int damage = 1; //For each pellet
    float soundStrength = 0.6f;

    unsigned int magazineSize;
    unsigned int ammo;
    unsigned int pelletCount = 1;
    float spread = 0.0f;    //Radians, from the first to the last pellet
    float recoil = 0.012f;  //How far the gun is pushed back
    float knockback = 0.0f;
    float tracerWidth = 0.035f;

    Sprite sprite;

private:
    float currentRecoil = 0.0f;
    glm::vec2 shoulder = {0,0};

    float perfectReloadBeat = 0.0f;    //Position in the song, in beats
    bool reloadAttemptUsed = false;    //Only one try for each reload

    void startReload();

    void shootPellet(float angle, std::vector<std::pair<class EntityLiving*, int>>& hits) const;
};


#endif //RHYTHM_WEAPONBASE_H

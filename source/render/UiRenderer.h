//
// Created by Alienso on 10.8.2024.
//

#ifndef RHYTHM_UIRENDERER_H
#define RHYTHM_UIRENDERER_H


#include "render/sprite/Sprite.h"
#include "reference/Reference.h"
#include "ui/Crosshair.h"

class UiRenderer {

public:
    UiRenderer();
    void onRender();

    Crosshair& getCrosshair();

    static bool showCollisionBoxes;
    static bool showTriggerBoxes;
private:
    Crosshair crosshair;
    Sprite multiplierFrame{Textures::MULTIPLIER_FRAME};
    Sprite multiplierFlame{Textures::FLAME_CIRCLE, 12};
    Sprite collisionBox{Textures::COLLISION_BOX};
    Sprite triggerBoxEdge{Textures::BLANK};

    void renderCollisionBoxes();
    void renderTriggerBoxes();
};


#endif //RHYTHM_UIRENDERER_H

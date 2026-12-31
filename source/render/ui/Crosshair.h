//
// Created by Vladimir Arsenijevic on 31.12.2026.
//

#ifndef RHYTHM_CROSSHAIR_H
#define RHYTHM_CROSSHAIR_H

#include "reference/Reference.h"
#include "render/sprite/Sprite.h"
#include "sound/BeatOffsetType.h"

class Crosshair {

public:
    Crosshair();
    void onRender();

    void showBeatFeedback(BeatOffsetType* beatOffset);
    void showReloadPress(int reloadBeat);

    [[nodiscard]] glm::vec2 getPos() const;
    void setPos(glm::vec2 pos);

private:
    enum CrosshairColumn { CROSSHAIR_NORMAL, CROSSHAIR_GOOD, CROSSHAIR_PERFECT };
    enum RingRow { RING_BEAT, RING_RELOAD, RING_PRESS_MARK };
    static constexpr int NO_BEAT = -1000;

    Sprite cursor{Textures::CURSOR};
    Sprite beatRing{Textures::BEAT_RING};

    CrosshairColumn glow = CROSSHAIR_GOOD;
    float glowEndTime = 0.0f;

    int pressedReloadBeat = NO_BEAT; //Ring for this beat is already used
    glm::vec2 pressMarkPos = {0, 0};
    glm::vec4 pressMarkTint = glm::vec4(0.0f);
    unsigned int pressMarkFrame = 0;
    float pressMarkEndTime = 0.0f;

    [[nodiscard]] static unsigned int getRingFrame(float beatsLeft);
    void leavePressMark(float beatsLeft, const glm::vec4& tint);
};


#endif //RHYTHM_CROSSHAIR_H

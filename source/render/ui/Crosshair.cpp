//
// Created by Vladimir Arsenijevic on 31.12.2026.
//

#include "Crosshair.h"
#include "manager/BeatManager.h"
#include "reference/Configuration.h"
#include "reference/Global.h"

#include <algorithm>
#include <cmath>
#include <GLFW/glfw3.h>

static constexpr float crosshairPixel = 2.0f / 450.0f; //Size of one texture pixel. Two pixels on the screen when window height is 900
static constexpr float glowDuration = 0.3f;
static constexpr float glowFadeTime = 0.15f;

//Radius of the rings, in texture pixels
static constexpr float targetRadius = 8.0f; //Same as the ring in the crosshair texture
static constexpr float radiusPerBeat = 16.0f;
static constexpr int ringFrameCount = 24;

static constexpr float pressMarkDuration = 0.45f;
static constexpr float pressMarkFadeTime = 0.3f;
static constexpr float pressMarkAlpha = 0.55f;

Crosshair::Crosshair() {
    cursor.scale = glm::vec2(12.5f * crosshairPixel * Configuration::cursorScale);
    cursor.stateMachine = SpriteStateMachine(1, 3);
    beatRing.stateMachine = SpriteStateMachine(3, ringFrameCount);
}

void Crosshair::onRender() {
    constexpr float fadeInBeats = 0.25f;
    constexpr float fadeOutBeats = 0.35f;
    const glm::vec4 noTint = glm::vec4(0.0f);
    const glm::vec2 ringScale = glm::vec2(27.5f * crosshairPixel * Configuration::cursorScale);

    const float beat = BeatManager::getCurrentBeat();
    if (std::abs(beat - (float)pressedReloadBeat) > 1.0f)
        pressedReloadBeat = NO_BEAT;

    cursor.drawFrame(cursor.translate, 0, CROSSHAIR_NORMAL, false, noTint, 1.0f);

    //The next ring appears while the previous one is still fading out
    const int previousBeat = (int)std::floor(beat);
    for (int ringBeat : { previousBeat, previousBeat + 1 }) {
        if (ringBeat == pressedReloadBeat)
            continue;
        float beatsLeft = (float)ringBeat - beat;
        float alpha = beatsLeft > 0 ? std::min((1.0f - beatsLeft) / fadeInBeats, 1.0f) : 1.0f + beatsLeft / fadeOutBeats;
        if (alpha <= 0)
            continue;
        unsigned int row = Global::player->currentWeapon->isPerfectReloadBeat(ringBeat) ? RING_RELOAD : RING_BEAT;
        //Scaled to the exact radius, since frames are one pixel apart
        unsigned int frame = getRingFrame(beatsLeft);
        beatRing.scale = ringScale * (targetRadius + radiusPerBeat * beatsLeft) / (float)(frame + 1);
        beatRing.drawFrame(cursor.translate, row, frame, false, noTint, alpha);
    }

    beatRing.scale = ringScale;
    float markTimeLeft = pressMarkEndTime - (float)glfwGetTime();
    if (markTimeLeft > 0)
        beatRing.drawFrame(pressMarkPos, RING_PRESS_MARK, pressMarkFrame, false, pressMarkTint, pressMarkAlpha * std::min(markTimeLeft / pressMarkFadeTime, 1.0f));

    float glowTimeLeft = glowEndTime - (float)glfwGetTime();
    if (glowTimeLeft > 0)
        cursor.drawFrame(cursor.translate, 0, glow, false, noTint, std::min(glowTimeLeft / glowFadeTime, 1.0f));
}

//Each frame of the texture is a ring with one pixel larger radius
unsigned int Crosshair::getRingFrame(float beatsLeft) {
    float radius = targetRadius + radiusPerBeat * beatsLeft;
    return (unsigned int)std::clamp((int)std::round(radius), 1, ringFrameCount) - 1;
}

void Crosshair::showBeatFeedback(BeatOffsetType* beatOffset) {
    glow = beatOffset == BeatOffsetType::PERFECT ? CROSSHAIR_PERFECT : CROSSHAIR_GOOD;
    glowEndTime = beatOffset == BeatOffsetType::MISS ? 0.0f : (float)glfwGetTime() + glowDuration;

    const float beat = BeatManager::getCurrentBeat();
    leavePressMark(std::round(beat) - beat, glm::vec4(0.91f, 0.86f, 0.75f, 1.0f)); //Same color as the closing ring
}

void Crosshair::showReloadPress(int reloadBeat) {
    pressedReloadBeat = reloadBeat;
    leavePressMark((float)reloadBeat - BeatManager::getCurrentBeat(), glm::vec4(0.0f)); //Texture is already golden
}

void Crosshair::leavePressMark(float beatsLeft, const glm::vec4& tint) {
    pressMarkPos = cursor.translate;
    pressMarkTint = tint;
    pressMarkFrame = std::max(getRingFrame(beatsLeft), 2u); //Smaller ones would be hidden behind the dot
    pressMarkEndTime = (float)glfwGetTime() + pressMarkDuration;
}

glm::vec2 Crosshair::getPos() const {
    return cursor.translate;
}

void Crosshair::setPos(glm::vec2 pos) {
    cursor.translate = pos;
}

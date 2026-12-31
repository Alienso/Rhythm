//
// Created by Alienso on 16.4.2025.
//

#include "Camera.h"
#include "reference/Global.h"

#include <algorithm>
#include <cmath>

Camera::Camera() {

}

const glm::vec2 &Camera::getOffset() const {
    return viewOffset;
}

void Camera::setOffset(float x, float y) {
    viewOffset = {x, y};
}

void Camera::onUpdate(float deltaTime) {
    const glm::vec2& playerPos = Global::player->pos();

    glm::vec2 target = playerPos - glm::clamp(playerPos - viewOffset, -Configuration::cameraDeadZone, Configuration::cameraDeadZone);
    target.x = updateLookAhead(deltaTime);
    target = limitToBounds(target);

    viewOffset.x += (target.x - viewOffset.x) * (1.0f - std::exp(-Configuration::cameraFollowSpeed.x * deltaTime));
    viewOffset.y += (target.y - viewOffset.y) * (1.0f - std::exp(-Configuration::cameraFollowSpeed.y * deltaTime));
}

float Camera::updateLookAhead(float deltaTime) {
    const float playerX = Global::player->pos().x;

    float mouse = Global::crosshair->getPos().x / Configuration::aspectRatio;
    float strength = (std::abs(mouse) - Configuration::cameraMouseDeadZone) / (Configuration::fullLookAheadAt - Configuration::cameraMouseDeadZone);
    strength = std::clamp(strength, 0.0f, 1.0f);

    float followTarget = playerX - std::clamp(playerX - followX, -Configuration::cameraDeadZone, Configuration::cameraDeadZone);
    followX += (followTarget - followX) * (1.0f - std::exp(-Configuration::cameraFollowSpeed.x * deltaTime));

    float wantedLookAhead = strength * (std::copysign(Configuration::cameraLookAhead, mouse) + playerX - followX);
    lookAhead += (wantedLookAhead - lookAhead) * (1.0f - std::exp(-Configuration::cameraLookAheadSpeed * deltaTime));

    return followTarget + lookAhead;
}

void Camera::snapToPlayer() {
    followX = Global::player->pos().x;
    lookAhead = 0.0f;
    viewOffset = limitToBounds(Global::player->pos());
}

static float limitAxis(float target, float min, float max, float halfView) {
    float lowest = min + halfView;
    float highest = max - halfView;
    if (lowest >= highest)
        return (min + max) / 2.0f; //Area is not larger than the screen, so it's centered
    return std::clamp(target, lowest, highest);
}

glm::vec2 Camera::limitToBounds(glm::vec2 target) {
    const Room& room = Global::currentLevel->getCurrentRoom();
    const auto& levelBounds = Global::currentLevel->bounds;
    const glm::vec2& playerPos = Global::player->pos();

    //Room limits the camera only during the fight, and only horizontally
    bool isLockedInRoom = room.isLocked() && room.bounds &&
                          playerPos.x >= room.bounds->minX && playerPos.x <= room.bounds->maxX &&
                          playerPos.y >= room.bounds->minY && playerPos.y <= room.bounds->maxY;

    if (isLockedInRoom)
        target.x = limitAxis(target.x, room.bounds->minX, room.bounds->maxX, Configuration::aspectRatio);
    else if (levelBounds)
        target.x = limitAxis(target.x, levelBounds->minX, levelBounds->maxX, Configuration::aspectRatio);

    if (levelBounds)
        target.y = limitAxis(target.y, levelBounds->minY, levelBounds->maxY, 1.0f); //Screen is always 2 units tall
    return target;
}

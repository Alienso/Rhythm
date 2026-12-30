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
    const glm::vec2 oldOffset = viewOffset;
    const glm::vec2& playerPos = Global::player->pos();

    //Camera wants to keep the player at the edge of the dead zone. Inside of it, target is the current position
    glm::vec2 target = playerPos - glm::clamp(playerPos - viewOffset, -Configuration::cameraDeadZone, Configuration::cameraDeadZone);
    target = limitToBounds(target);

    //Covers the same part of the remaining distance in the same time, regardless of the frame rate
    viewOffset.x += (target.x - viewOffset.x) * (1.0f - std::exp(-Configuration::cameraFollowSpeed.x * deltaTime));
    viewOffset.y += (target.y - viewOffset.y) * (1.0f - std::exp(-Configuration::cameraFollowSpeed.y * deltaTime));

    if (viewOffset.x != oldOffset.x)
        Global::currentLevel->onCameraMove((viewOffset.x - oldOffset.x) * Configuration::cameraBackgroundSpeed);
}

void Camera::snapToPlayer() {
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

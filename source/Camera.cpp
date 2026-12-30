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
    target = limitToRoom(target);

    //Covers the same part of the remaining distance in the same time, regardless of the frame rate
    viewOffset.x += (target.x - viewOffset.x) * (1.0f - std::exp(-Configuration::cameraFollowSpeed.x * deltaTime));
    viewOffset.y += (target.y - viewOffset.y) * (1.0f - std::exp(-Configuration::cameraFollowSpeed.y * deltaTime));

    if (viewOffset.x != oldOffset.x)
        Global::currentLevel->onCameraMove((viewOffset.x - oldOffset.x) * Configuration::cameraBackgroundSpeed);
}

void Camera::snapToPlayer() {
    viewOffset = limitToRoom(Global::player->pos());
}

static float limitAxis(float target, float min, float max, float halfView) {
    float lowest = min + halfView;
    float highest = max - halfView;
    if (lowest >= highest)
        return (min + max) / 2.0f; //Room is not larger than the screen, so it's centered
    return std::clamp(target, lowest, highest);
}

glm::vec2 Camera::limitToRoom(glm::vec2 target) {
    const auto& bounds = Global::currentLevel->getCurrentRoom().bounds;
    const glm::vec2& playerPos = Global::player->pos();

    //Outside the room, for example in a hallway, camera is not limited
    if (!bounds || playerPos.x < bounds->minX || playerPos.x > bounds->maxX || playerPos.y < bounds->minY || playerPos.y > bounds->maxY)
        return target;

    //Screen is always 2 units tall
    return { limitAxis(target.x, bounds->minX, bounds->maxX, Configuration::aspectRatio), limitAxis(target.y, bounds->minY, bounds->maxY, 1.0f) };
}

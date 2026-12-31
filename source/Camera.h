//
// Created by Alienso on 16.4.2025.
//

#ifndef RHYTHM_CAMERA_H
#define RHYTHM_CAMERA_H


#include <glm/vec2.hpp>

class Camera {

public:
    Camera();

    void onUpdate(float deltaTime);
    void snapToPlayer();
    [[nodiscard]] const glm::vec2& getOffset() const;
    void setOffset(float x, float y);

private:
    glm::vec2 viewOffset = {0,0};
    float followX = 0.0f; // Camera position without the look ahead
    float lookAhead = 0.0f; // How far it's leaning right now.

    float updateLookAhead(float deltaTime);
    static glm::vec2 limitToBounds(glm::vec2 target);
};


#endif //RHYTHM_CAMERA_H

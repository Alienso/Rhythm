//
// Created by Alienso on 23.9.2022.
//

#ifndef GRASSTERRAIN_CONFIGURATION_H
#define GRASSTERRAIN_CONFIGURATION_H

#include <glm/vec2.hpp>

class Configuration{

public:
    //Video
    static inline int windowWidth = 1600;
    static inline int windowHeight = 900;
    static inline float aspectRatio = (float)windowWidth / (float)windowHeight;

    //Mouse
    static float mouseSensitivityX;
    static float mouseSensitivityY;

    //Keyboard
    static float jumpStrength;
    static float jumpBounciness;

    //Dash
    static float dashStrength;
    static float dashDuration; //in seconds
    static float dashCooldown; //in seconds, counted from the start of the dash

    //Sound
    static float masterVolume;

    //Gameplay
    static unsigned int comboDecayAmount; //per second
    static float comboDecayDelay; //in seconds
    static float allowedBeatOffsetPerfect; // % of the second that beat can be off so it is considered perfect (0.01 = 10ms)
    static float allowedBeatOffsetGood; // % of the second that beat can be off so it is considered perfect (0.1 = 100ms)

    //Camera
    static glm::vec2 cameraFollowSpeed; // How far the player can move before the camera follows
    static float cameraDeadZone; // How quickly it catches up, sideways and vertically
    static float cameraMouseDeadZone; // Where the mouse lean starts
    static float cameraLookAhead; // How far it leans
    static float cameraLookAheadSpeed; // How fast it leans
    static float fullLookAheadAt; // Where the lean reaches its maximum

    //UI
    static float cursorScale; //Scale Percent

    //Physics
    static float gravityStrength;
    static float gravityFallMultiplier;
    static float maxYSpeed;
    static float maxXSpeed;

    Configuration()= default;
};

#endif //GRASSTERRAIN_CONFIGURATION_H

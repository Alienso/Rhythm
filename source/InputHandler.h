//
// Created by Alienso on 21.4.2024.
//

#ifndef VOXEL_INPUTHANDLER_H
#define VOXEL_INPUTHANDLER_H


#include <glm/vec2.hpp>

class GLFWwindow;
class Rhythm;

class InputHandler {
public:
    explicit InputHandler(Rhythm* app);
    void processMouseInput();
    void processMouseClickInput();
    void processKeyboardInput(double deltaTime);

private:
    Rhythm* app;
    glm::dvec2 previousMousePos = {0, 0};

};


#endif //VOXEL_INPUTHANDLER_H

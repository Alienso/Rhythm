//
// Created by Alienso on 21.4.2024.
//

#include "InputHandler.h"
#include "reference/Configuration.h"
#include "reference/Global.h"
#include "Rhythm.h"
#include "manager/BeatManager.h"

#include <algorithm>
#include <GLFW/glfw3.h>

static constexpr float distancePerMouseStep = 1.0f / 900.0f;

InputHandler::InputHandler(Rhythm* app) : app(app) {
    glfwGetCursorPos(app->window, &previousMousePos.x, &previousMousePos.y);
}

void InputHandler::processMouseInput() {

    glm::dvec2 mousePos;
    glfwGetCursorPos(app->window, &mousePos.x, &mousePos.y);
    glm::vec2 movement = mousePos - previousMousePos;
    previousMousePos = mousePos;

    if (glfwGetInputMode(app->window, GLFW_CURSOR) == GLFW_CURSOR_NORMAL) {
        return;
    }

    Crosshair& crosshair = app->uiRenderer->getCrosshair();
    glm::vec2 pos = crosshair.getPos();
    pos.x += movement.x * Configuration::mouseSensitivityX * distancePerMouseStep;
    pos.y -= movement.y * Configuration::mouseSensitivityY * distancePerMouseStep;

    pos.x = std::clamp(pos.x, -Configuration::aspectRatio, Configuration::aspectRatio);
    pos.y = std::clamp(pos.y, -1.0f, 1.0f);
    crosshair.setPos(pos);
}

void InputHandler::processMouseClickInput() {

    if (glfwGetInputMode(app->window, GLFW_CURSOR) == GLFW_CURSOR_NORMAL) {
        return;
    }

    static bool leftReleased = true;
    bool leftPressed = glfwGetMouseButton(app->window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    if (leftPressed && leftReleased) {
        if (Global::player->canAttack()) {
            float currentOffset = BeatManager::getCurrentOffset();
            BeatOffsetType* beatOffset = BeatOffsetType::from(currentOffset);
            Global::player->attack(beatOffset);
        } else if (Global::player->currentWeapon->getAmmo() == 0) {
            Global::player->currentWeapon->startReload();
        }
    }
    leftReleased = !leftPressed;

    static bool rightReleased = true;
    bool rightPressed = glfwGetMouseButton(app->window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    if (rightPressed && rightReleased)
        Global::player->meleeAttack(BeatOffsetType::from(BeatManager::getCurrentOffset()));
    rightReleased = !rightPressed;
}

void InputHandler::processKeyboardInput(double deltaTime) {
    static bool escapeReleased = true;
    if (glfwGetKey(app->window, GLFW_KEY_ESCAPE) == GLFW_PRESS && escapeReleased) {
        int mode = glfwGetInputMode(app->window, GLFW_CURSOR);
        glfwSetInputMode(app->window, GLFW_CURSOR, mode == GLFW_CURSOR_NORMAL ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
        escapeReleased = false;
    } else if (glfwGetKey(app->window, GLFW_KEY_ESCAPE) == GLFW_RELEASE) {
        escapeReleased = true;
    }
    if (glfwGetKey(app->window, GLFW_KEY_Q) == GLFW_PRESS) {
        glfwSetWindowShouldClose(app->window, true);
    }

    Player& player = *Global::player;

    if (glfwGetKey(app->window, GLFW_KEY_D) == GLFW_PRESS)
        player.setMoveInput(1.0f);
    else if (glfwGetKey(app->window, GLFW_KEY_A) == GLFW_PRESS)
        player.setMoveInput(-1.0f);
    else
        player.setMoveInput(0.0f);

    if (glfwGetKey(app->window, GLFW_KEY_SPACE) == GLFW_PRESS)
        player.jump();
    else
        player.releaseJump();

    static bool shiftReleased = true;
    bool shiftPressed = glfwGetKey(app->window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
    if (shiftPressed && shiftReleased)
        player.dash();
    shiftReleased = !shiftPressed;

    if (glfwGetKey(app->window, GLFW_KEY_1) == GLFW_PRESS)
        player.equip(Weapons::PISTOL);
    if (glfwGetKey(app->window, GLFW_KEY_2) == GLFW_PRESS)
        player.equip(Weapons::SHOTGUN);

    static bool reloadReleased = true;
    bool reloadPressed = glfwGetKey(app->window, GLFW_KEY_R) == GLFW_PRESS;
    if (reloadPressed && reloadReleased)
        player.currentWeapon->onReloadPressed();
    reloadReleased = !reloadPressed;
}

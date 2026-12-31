//
// Created by Alienso on 10.8.2024.
//

#include "UiRenderer.h"
#include "Shader.h"
#include "glad/glad.h"
#include "physics/AxisAlignedBB.h"
#include "reference/Global.h"
#include "level/Level.h"

bool UiRenderer::showCollisionBoxes = false;
bool UiRenderer::showTriggerBoxes = false;

UiRenderer::UiRenderer() {
    cursor.scale = {0.025 * Configuration::cursorScale,0.025 * Configuration::cursorScale};

    multiplierFrame.translate = {0.0, 0.8};
    multiplierFrame.scale = {0.15,0.15};

    multiplierFlame.translate= {0.0,0.8};
    multiplierFlame.scale = {0.2,0.2};
    multiplierFlame.stateMachine.setDuration(0.95f);
}

void UiRenderer::onRender() {

    glm::vec2 cameraOffsetCopy = Global::camera->getOffset();
    Global::camera->setOffset(0, 0);

    //draw Mouse
    Shader *shader = Shaders::SPRITE_STATIC;
    shader->use();

    cursor.bind();
    shader->setInt("texture1", 0);
    shader->setVec2("translation", cursor.translate);
    shader->setFloat("rotation", cursor.rotation);
    shader->setVec2("scale", cursor.scale);
    shader->setVec2("cameraOffset", {0, 0});
    glDrawArrays(GL_TRIANGLES, 0, 6);

    //draw multiplier flame
    multiplierFlame.onRender();

    //draw multiplier frame
    shader->use();
    multiplierFrame.bind();
    shader->setInt("texture1", 0);
    shader->setVec2("translation", multiplierFrame.translate);
    shader->setFloat("rotation", multiplierFrame.rotation);
    shader->setVec2("scale", multiplierFrame.scale);
    shader->setVec2("cameraOffset", {0, 0});
    glDrawArrays(GL_TRIANGLES, 0, 6);

    Global::camera->setOffset(cameraOffsetCopy.x, cameraOffsetCopy.y);

    if (showCollisionBoxes)
        renderCollisionBoxes();
    if (showTriggerBoxes)
        renderTriggerBoxes();

}

void UiRenderer::renderCollisionBoxes() {
    const std::vector<AxisAlignedBB>& collisionBoxes = Global::physicsEngine->getCollisionBoxes();
    for (const AxisAlignedBB& collisionBB : collisionBoxes){
        collisionBox.scale = { (collisionBB.maxX - collisionBB.minX) / 2.0f , (collisionBB.maxY - collisionBB.minY) / 2.0f };
        collisionBox.translate = { (collisionBB.maxX + collisionBB.minX) / 2.0f, (collisionBB.maxY + collisionBB.minY) / 2.0f };
        collisionBox.onRender();
    }
}

void UiRenderer::renderTriggerBoxes() {
    constexpr float halfThickness = 0.004f;

    for (const Room& room : Global::currentLevel->getRooms()) {
        for (const Trigger& trigger : room.triggers) {
            const AxisAlignedBB& box = trigger.bounds;
            glm::vec2 center = box.getCenter();
            triggerBoxEdge.tint = trigger.isUsed ? glm::vec4(0.6f, 0.6f, 0.6f, 1.0f) : glm::vec4(0.0f, 0.9f, 1.0f, 1.0f);

            triggerBoxEdge.scale = { box.getWidth() / 2.0f, halfThickness };
            for (float y : { box.minY + halfThickness, box.maxY - halfThickness }) {
                triggerBoxEdge.translate = { center.x, y };
                triggerBoxEdge.onRender();
            }
            triggerBoxEdge.scale = { halfThickness, box.getHeight() / 2.0f };
            for (float x : { box.minX + halfThickness, box.maxX - halfThickness }) {
                triggerBoxEdge.translate = { x, center.y };
                triggerBoxEdge.onRender();
            }
        }
    }
}

Sprite &UiRenderer::getCursor() {
    return cursor;
}

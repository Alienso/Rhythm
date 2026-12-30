//
// Created by Alienso on 3.8.2024.
//

#include "Sprite.h"
#include "render/Shader.h"
#include "reference/Reference.h"
#include "entity/Entity.h"
#include "glad/glad.h"
#include "GLFW/glfw3.h"
#include "reference/Global.h"

Sprite::Sprite(Texture* tex) : texture(tex) {

}

Sprite::Sprite(Texture *texture, unsigned int animationStates) : texture(texture) {
    stateMachine = SpriteStateMachine(1, animationStates);
    stateMachine.setTexturesCount({animationStates});
}


Texture *Sprite::getTexture() const {
    return texture;
}

void Sprite::bind() const {
    getTexture()->bind(0);
    glBufferWrapper.va.bind();
}

void Sprite::onRender() const {
    drawFrame(parent != nullptr ? translate + parent->pos() : translate, stateMachine.getRow(), stateMachine.getAnimationFrame(), invertTex, tint, alpha);
}

void Sprite::drawFrame(glm::vec2 position, unsigned int row, unsigned int column, bool inverted, const glm::vec4& tint, float alpha) const {
    Shader* shader = Shaders::SPRITE;
    shader->use();
    bind();
    shader->setInt("texture1", 0);
    shader->setVec2("translation", position);
    shader->setFloat("rotation", rotation);
    shader->setVec2("scale", scale);
    shader->setVec2("cameraOffset", Global::camera->getOffset());
    shader->setUInt("column", column);
    shader->setUInt("columnMax", stateMachine.getTextureWidth());
    shader->setUInt("row", row);
    shader->setUInt("rowMax", stateMachine.getStateCount());
    shader->setBool("invertTex", inverted);
    shader->setVec4("tint", tint);
    shader->setFloat("alpha", alpha);
    shader->setFloat("time", (float)glfwGetTime());

    glDrawArrays(GL_TRIANGLES, 0, 6);
}
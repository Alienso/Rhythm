//
// Created by Alienso on 3.8.2024.
//

#ifndef RHYTHM_SPRITE_H
#define RHYTHM_SPRITE_H

#include "render/Texture.h"
#include "glm/vec2.hpp"
#include "glm/vec4.hpp"
#include "glm/mat3x3.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "render/buffer/GlBufferWrapper.h"

#include "reference/Configuration.h"
#include "SpriteStateMachine.h"

inline float quadVertices[] = {
        // positions // texture Coords
        -1.0f,  1.0f, 0.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
        1.0f,  1.0f, 1.0f, 1.0f,

        1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
        1.0f, -1.0f, 1.0f, 0.0f,
};

/*inline float quadVerticesScaled[] = {
        // positions // texture Coords
        -1.0f/Configuration::aspectRatio,  1.0f, 0.0f, 1.0f,
        -1.0f/Configuration::aspectRatio, -1.0f, 0.0f, 0.0f,
        1.0f/Configuration::aspectRatio,  1.0f, 1.0f, 1.0f,

        1.0f/Configuration::aspectRatio,  1.0f, 1.0f, 1.0f,
        -1.0f/Configuration::aspectRatio, -1.0f, 0.0f, 0.0f,
        1.0f/Configuration::aspectRatio, -1.0f, 1.0f, 0.0f,
};*/

struct AffineTransformations{
    AffineTransformations(glm::vec2 translation, glm::vec2 scale, float rotation) : translation(translation), scale(scale), rotation(rotation){}
    glm::vec2 translation = {0,0};
    glm::vec2 scale = {1.0,1.0};
    float rotation = 0;
};

class Entity;

class Sprite {

public:
    explicit Sprite(Texture* texture);
    Sprite(Texture* texture, unsigned int animationStates);
    [[nodiscard]] Texture* getTexture() const;

    void bind() const;
    void onRender() const;
    void drawFrame(glm::vec2 position, unsigned int row, unsigned int column, bool inverted, const glm::vec4& tint, float alpha) const;

    glm::vec2 translate = {0,0};
    glm::vec2 scale = {1.0,1.0};
    float rotation = 0;
    bool invertTex = false;
    glm::vec4 tint = {1.0, 1.0, 1.0, 0.0}; //Alpha is how much of the color is mixed in
    float alpha = 1.0f;

    SpriteStateMachine stateMachine;
    friend Entity;

protected:
    Texture* texture = nullptr;
    Entity* parent = nullptr;
    GlBufferWrapper glBufferWrapper{quadVertices, sizeof(quadVertices) / sizeof(float)};
};


#endif //RHYTHM_SPRITE_H

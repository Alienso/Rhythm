//
// Created by Alienso on 1.9.2024.
//

#include "ParallaxTexture.h"
#include "glad/glad.h"
#include "Shader.h"
#include "reference/Reference.h"
#include <cassert>

ParallaxTexture::ParallaxTexture(const std::vector<Texture*>& textures, const std::vector<float>& speedModifiers, const std::vector<bool>& repeatsVertically) :
    textures(textures),
    speedModifiers(speedModifiers) {

    assert(textures.size() == speedModifiers.size() && textures.size() == repeatsVertically.size());

    this->glBuffers.reserve(speedModifiers.size());

    for (size_t i=0; i<speedModifiers.size(); i++) {

        const float aspectRatio = (float)textures[i]->width / (float)textures[i]->height;
        float vertices[24] = {
                // positions // texture Coords
                -1.0f,  1.0f, 0.0f, 1.0f,
                -1.0f, -1.0f, 0.0f, 0.0f,
                1.0f,  1.0f, 1.0f / aspectRatio * Configuration::aspectRatio, 1.0f,

                1.0f,  1.0f, 1.0f / aspectRatio * Configuration::aspectRatio, 1.0f,
                -1.0f, -1.0f, 0.0f, 0.0f,
                1.0f, -1.0f, 1.0f / aspectRatio * Configuration::aspectRatio, 0.0f,
        };

        this->aspectRatios.push_back(aspectRatio);
        this->glBuffers.emplace_back(vertices, sizeof (vertices) / sizeof(float));

        //Above and below the texture, its first and last row are stretched, so e.g. ground doesn't show up in the sky
        textures[i]->bind(0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeatsVertically[i] ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    }
}

void ParallaxTexture::onRender(glm::vec2 cameraOffset) const {
    Shader* shader = Shaders::TEXTURE_PARALLAX;
    shader->use();

    for (size_t i=0; i<textures.size(); i++) {
        textures[i]->bind(0);
        glBuffers[i].va.bind();

        shader->setInt("texture1", 0);
        glm::vec2 textureSize = {2.0f * aspectRatios[i], 2.0f};
        shader->setVec2("offset", cameraOffset * speedModifiers[i] / textureSize);

        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
}

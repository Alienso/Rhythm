//
// Created by Alienso on 1.9.2024.
//

#ifndef RHYTHM_PARALLAXTEXTURE_H
#define RHYTHM_PARALLAXTEXTURE_H


#include "Texture.h"
#include "render/buffer/GlBufferWrapper.h"
#include <glm/vec2.hpp>

class ParallaxTexture {
public:
    ParallaxTexture(const std::vector<Texture*>& textures, const std::vector<float>& speedModifiers, const std::vector<bool>& repeatsVertically);

    void onRender(glm::vec2 cameraOffset) const;

private:
    std::vector<Texture*> textures;
    std::vector<float> speedModifiers; //Relative to tiles: 0 never moves, 1 moves together with tiles, more than 1 is in front of them
    std::vector<float> aspectRatios;
    std::vector<GlBufferWrapper> glBuffers;
};


#endif //RHYTHM_PARALLAXTEXTURE_H

//
// Created by Alienso on 13.8.2024.
//

#include "Particle.h"

Particle::Particle(Texture *texture, unsigned int animationStates, AffineTransformations &transformations, float lifeTime)
            : texture(texture), affineTransformations(transformations), animationStates(animationStates), lifetime(lifeTime) {

}

AffineTransformations Particle::getDefaultTransformations() const {
    return affineTransformations;
}

ParticleInstance::ParticleInstance(Particle *particle, AffineTransformations& trans, float lifeTime) : Sprite(particle->texture) {
    revive(particle, trans, lifeTime);
}

void ParticleInstance::revive(Particle *particle, AffineTransformations& trans, float lifeTime) {
    this->particle = particle;
    texture = particle->texture;
    lifetime = lifeTime > 0 ? lifeTime : particle->lifetime;

    translate = trans.translation;
    rotation = trans.rotation;
    scale = trans.scale;

    //Plays once, over the whole lifetime
    stateMachine = SpriteStateMachine(1, particle->animationStates);
    stateMachine.setClips({{0, particle->animationStates, lifetime, false}});
}

void ParticleInstance::onUpdate(float deltaTime) {
    if (lifetime > 0)
        lifetime-=deltaTime;
}

bool ParticleInstance::isDead() const {
    return lifetime <=0;
}

float ParticleInstance::getRemainingLife() const {
    return lifetime;
}
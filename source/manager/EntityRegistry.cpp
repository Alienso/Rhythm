//
// Created by Vladimir Arsenijevic on 29.12.2026.
//

#include "EntityRegistry.h"
#include "reference/Reference.h"

#include "entity/enemy/Nightmare.h"

EntityLiving *EntityRegistry::getInstance(int id) {
    return getInstance(id, {0, 0});
}

EntityLiving *EntityRegistry::getInstance(int id, glm::vec2 pos) {
    auto it = constructors.find(id);
    if (it == constructors.end()) {
        std::cout << "Invalid entity id " << id << '\n';
        exit(1);
    }

    return it->second(pos);
}

void EntityRegistry::init() {
    add<Nightmare>(Entities::NIGHTMARE);
}
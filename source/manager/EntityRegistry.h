//
// Created by Vladimir Arsenijevic on 29.12.2026.
//

#ifndef RHYTHM_ENTITYREGISTRY_H
#define RHYTHM_ENTITYREGISTRY_H

#include "entity/EntityLiving.h"

#include <unordered_map>

class EntityRegistry {

public:
    static void init();
    [[nodiscard]] static EntityLiving* getInstance(int id);
    [[nodiscard]] static EntityLiving* getInstance(int id, glm::vec2 pos);

private:
    using Constructor = EntityLiving* (*)(glm::vec2 pos);

    template<typename T>
    static void add(int id) {
        constructors[id] = [](glm::vec2 pos) -> EntityLiving* { return new T(pos); };
    }

    static inline std::unordered_map<int, Constructor> constructors;
};


#endif //RHYTHM_ENTITYREGISTRY_H

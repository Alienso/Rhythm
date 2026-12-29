//
// Created by Alienso on 22.8.2024.
//

#ifndef RHYTHM_NIGHTMARE_H
#define RHYTHM_NIGHTMARE_H

#include "entity/EntityLiving.h"

class Nightmare : public EntityLiving {
public:
    explicit Nightmare(glm::vec2 pos);
    ~Nightmare() override;

protected:
    void rebuildCollisionBoxes() override;
};


#endif //RHYTHM_NIGHTMARE_H

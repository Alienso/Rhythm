//
// Created by Vladimir Arsenijevic on 31.12.2026.
//

#ifndef RHYTHM_TRIGGERACTION_H
#define RHYTHM_TRIGGERACTION_H

#include <functional>
#include <nlohmann/json_fwd.hpp>

class Room;

//What happens when the player enters a trigger. It is called with the room the trigger belongs to
using TriggerAction = std::function<void(Room&)>;

class TriggerActions {
public:
    static TriggerAction create(const nlohmann::json& json);
};


#endif //RHYTHM_TRIGGERACTION_H

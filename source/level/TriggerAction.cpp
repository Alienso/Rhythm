//
// Created by Vladimir Arsenijevic on 31.12.2026.
//

#include "TriggerAction.h"
#include "Room.h"

#include <iostream>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>

//Reads parameters of the action from json, and returns a function which executes it
using Factory = TriggerAction (*)(const nlohmann::json& json);

static const std::unordered_map<std::string, Factory> factories = {
    {"startRoom", [](const nlohmann::json&) -> TriggerAction {
        return [](Room& room) { room.start(); };
    }},
};

TriggerAction TriggerActions::create(const nlohmann::json& json) {
    auto type = json.at("type").get<std::string>();
    auto it = factories.find(type);
    if (it == factories.end()) {
        std::cerr << "Unknown trigger action: " << type << '\n';
        exit(1);
    }
    return it->second(json);
}

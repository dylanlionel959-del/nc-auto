#pragma once
#include <Geode/Geode.hpp>

struct NCSettings {
    int difficulty = 4;          // 0 (Easy 2*) .. 9 (Extreme Demon)
    float margin = 50.f;         // 0 = mas estrecho, 100 = mas amplio
    float length = 120.f;        // bloques o segundos
    bool lengthInSeconds = false;
    bool flashing = true;
    cocos2d::ccColor3B main {255, 0, 0};
    cocos2d::ccColor3B pulse {255, 255, 255};
    cocos2d::ccColor3B detail {255, 255, 255};
};

namespace NCBuilder {
    // Devuelve el numero de objetos creados (0 si fallo)
    size_t build(NCSettings const& settings);
}

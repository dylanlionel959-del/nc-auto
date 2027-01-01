#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/TextInput.hpp>
#include <array>
#include "NCBuilder.hpp"

class NCGeneratorPopup : public geode::Popup {
public:
    static NCGeneratorPopup* create();

protected:
    NCSettings m_settings;
    std::array<int, 3> m_colorIndex {0, 4, 4};
    std::array<cocos2d::CCSprite*, 3> m_swatches {};
    std::array<cocos2d::CCLabelBMFont*, 3> m_colorLabels {};
    cocos2d::CCLabelBMFont* m_difficultyLabel = nullptr;
    geode::TextInput* m_marginInput = nullptr;
    geode::TextInput* m_lengthInput = nullptr;

    bool init() override;
    cocos2d::CCLabelBMFont* addLabel(char const* text, float x, float y, float scale);
    void addButton(char const* text, float x, float y, geode::Function<void()> action);
    void refresh();
    void generate();
};

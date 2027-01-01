#pragma once
#include <Geode/Geode.hpp>
#include "NCBuilder.hpp"

class NCGeneratorPopup : public geode::Popup<> {
protected:
    int m_selectedStars = 10;
    CCLabelBMFont* m_starsLabel = nullptr;
    CCTextInputNode* m_songInput = nullptr;
    CCTextInputNode* m_bpmInput = nullptr;

    bool setup() override;
    void onSelectStars(CCObject* sender);
    void onFetchBPM(CCObject* sender);
    void onGenerate(CCObject* sender);

public:
    static NCGeneratorPopup* create();
};

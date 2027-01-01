#include "NCGeneratorPopup.hpp"
#include <cstdlib>

using namespace geode::prelude;

NCGeneratorPopup* NCGeneratorPopup::create() {
    auto ret = new NCGeneratorPopup();
    if (ret->initAnchored(390.f, 260.f, "GJ_square01.png")) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool NCGeneratorPopup::setup() {
    this->setTitle("Auto Nine Circles (Rampas 3x)");

    auto winSize = m_mainLayer->getContentSize();

    m_starsLabel = CCLabelBMFont::create("Estrellas: 10", "bigFont.fnt");
    m_starsLabel->setScale(0.55f);
    m_starsLabel->setPosition({ winSize.width / 2.f, winSize.height - 52.f });
    m_mainLayer->addChild(m_starsLabel);

    auto starMenu = CCMenu::create();
    starMenu->setPosition({ winSize.width / 2.f, winSize.height - 88.f });

    const int starValues[9] = { 2, 3, 4, 5, 6, 7, 8, 9, 10 };
    for (int i = 0; i < 9; ++i) {
        int val = starValues[i];
        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(std::to_string(val).c_str(), "goldFont.fnt", "GJ_button_04.png", 0.7f),
            this,
            menu_selector(NCGeneratorPopup::onSelectStars)
        );
        btn->setTag(val);
        btn->setPosition({ (i - 4) * 37.f, 0.f });
        starMenu->addChild(btn);
    }
    m_mainLayer->addChild(starMenu);

    m_songInput = CCTextInputNode::create(120.f, 30.f, "Song ID", "bigFont.fnt");
    m_songInput->setPosition({ winSize.width * 0.25f, winSize.height * 0.44f });
    m_songInput->setAllowedChars("0123456789");
    m_mainLayer->addChild(m_songInput);

    auto bpmBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Auto BPM", "goldFont.fnt", "GJ_button_02.png", 0.6f),
        this,
        menu_selector(NCGeneratorPopup::onFetchBPM)
    );
    auto bpmMenu = CCMenu::createWithItem(bpmBtn);
    bpmMenu->setPosition({ winSize.width * 0.52f, winSize.height * 0.44f });
    m_mainLayer->addChild(bpmMenu);

    m_bpmInput = CCTextInputNode::create(95.f, 30.f, "BPM", "bigFont.fnt");
    m_bpmInput->setPosition({ winSize.width * 0.78f, winSize.height * 0.44f });
    m_bpmInput->setAllowedChars("0123456789.");
    m_bpmInput->setString("140");
    m_mainLayer->addChild(m_bpmInput);

    auto genBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Generar 3x", "goldFont.fnt", "GJ_button_01.png", 0.85f),
        this,
        menu_selector(NCGeneratorPopup::onGenerate)
    );
    auto genMenu = CCMenu::createWithItem(genBtn);
    genMenu->setPosition({ winSize.width / 2.f, 44.f });
    m_mainLayer->addChild(genMenu);

    return true;
}

void NCGeneratorPopup::onSelectStars(CCObject* sender) {
    if (auto node = typeinfo_cast<CCNode*>(sender)) {
        m_selectedStars = node->getTag();
        m_starsLabel->setString(fmt::format("Estrellas: {}", m_selectedStars).c_str());
    }
}

void NCGeneratorPopup::onFetchBPM(CCObject*) {
    int songID = m_songInput ? std::atoi(m_songInput->getString()) : 0;
    float currentBPM = (m_bpmInput && m_bpmInput->getString()[0] != '\0')
        ? static_cast<float>(std::atof(m_bpmInput->getString()))
        : 140.f;

    if (auto cached = NCBuilder::getCachedBPMForSong(songID)) {
        m_bpmInput->setString(fmt::format("{:.1f}", *cached).c_str());
        Notification::create("BPM cargado desde caché local", NotificationIcon::Success)->show();
        return;
    }

    Notification::create("Buscando BPM del Song ID...", NotificationIcon::Info)->show();

    NCBuilder::fetchBPMForSongAsync(songID, currentBPM, [this](float bpm, bool fromRemote) {
        if (m_bpmInput) {
            m_bpmInput->setString(fmt::format("{:.1f}", bpm).c_str());
        }
        if (fromRemote) {
            Notification::create(fmt::format("BPM detectado: {:.1f}", bpm), NotificationIcon::Success)->show();
        } else {
            Notification::create("Sin BPM remoto; se mantuvo el valor manual", NotificationIcon::Warning)->show();
        }
    });
}

void NCGeneratorPopup::onGenerate(CCObject*) {
    auto editor = LevelEditorLayer::get();
    if (!editor) return;

    NCBuildOptions opts;
    opts.stars = m_selectedStars;
    opts.songID = m_songInput ? std::atoi(m_songInput->getString()) : 0;
    opts.bpm = (m_bpmInput && m_bpmInput->getString()[0] != '\0')
        ? static_cast<float>(std::atof(m_bpmInput->getString()))
        : 140.f;

    NCBuilder::build(editor, opts);
    this->onClose(nullptr);
}

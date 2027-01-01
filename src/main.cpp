#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include "NCGeneratorPopup.hpp"

using namespace geode::prelude;

class $modify(NCModEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto spr = ButtonSprite::create("NC 3x", "goldFont.fnt", "GJ_button_01.png", 0.65f);
        auto btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(NCModEditorUI::onOpenNCGenerator)
        );

        auto menu = CCMenu::createWithItem(btn);
        menu->setID("auto-nc-menu"_spr);
        menu->setPosition({ 75.f, 260.f });
        this->addChild(menu);

        return true;
    }

    void onOpenNCGenerator(CCObject*) {
        if (auto popup = NCGeneratorPopup::create()) {
            popup->show();
        }
    }
};

#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include "NCGeneratorPopup.hpp"

using namespace geode::prelude;

class $modify(NCEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto menu = this->getChildByID("editor-buttons-menu");
        if (!menu) {
            log::warn("No se encontro editor-buttons-menu");
            return true;
        }

        auto sprite = ButtonSprite::create("NC\nGen", 30, true, "bigFont.fnt", "GJ_button_04.png", 30.f, .5f);
        auto button = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(NCEditorUI::onNCGen));
        button->setID("nc-gen-button"_spr);
        menu->addChild(button);
        menu->updateLayout();
        return true;
    }

    void onNCGen(CCObject*) {
        if (auto popup = NCGeneratorPopup::create()) popup->show();
    }
};

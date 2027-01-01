#include "NCGeneratorPopup.hpp"

using namespace geode::prelude;

namespace {
    constexpr char const* DIFFICULTIES[10] = {
        "Easy 2★", "Normal 3★", "Hard 4-5★", "Harder 6-7★", "Insane 8-9★",
        "Easy Demon 10★", "Medium Demon 10★", "Hard Demon 10★",
        "Insane Demon 10★", "Extreme Demon 10★"
    };

    struct Preset { char const* name; ccColor3B color; };
    const Preset PRESETS[] = {
        {"Rojo", {255, 0, 0}}, {"Azul", {0, 90, 255}}, {"Morado", {160, 0, 255}},
        {"Verde", {0, 220, 60}}, {"Blanco", {255, 255, 255}}, {"Negro", {0, 0, 0}},
        {"Cian", {0, 230, 255}}, {"Amarillo", {255, 220, 0}},
    };
    constexpr int PRESET_COUNT = 8;

    // Las fuentes .fnt de GD no tienen el caracter de estrella
    std::string displayName(int i) {
        std::string s = DIFFICULTIES[i];
        auto pos = s.find("★");
        if (pos != std::string::npos) s.replace(pos, std::string("★").size(), "*");
        return s;
    }
}

NCGeneratorPopup* NCGeneratorPopup::create() {
    auto ret = new NCGeneratorPopup();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

CCLabelBMFont* NCGeneratorPopup::addLabel(char const* text, float x, float y, float scale) {
    auto label = CCLabelBMFont::create(text, "bigFont.fnt");
    label->setScale(scale);
    label->setPosition({x, y});
    m_mainLayer->addChild(label);
    return label;
}

void NCGeneratorPopup::addButton(char const* text, float x, float y, geode::Function<void()> action) {
    auto sprite = ButtonSprite::create(text);
    sprite->setScale(.6f);
    auto button = CCMenuItemExt::createSpriteExtra(
        sprite, [action = std::move(action)](auto) mutable { action(); });
    button->setPosition({x, y});
    m_buttonMenu->addChild(button);
}

bool NCGeneratorPopup::init() {
    if (!Popup::init(380.f, 280.f)) return false;
    this->setTitle("Auto Nine Circles");

    // Dificultad
    m_difficultyLabel = addLabel("", 190, 238, .5f);
    addButton("<", 50, 238, [this] {
        m_settings.difficulty = (m_settings.difficulty + 9) % 10;
        refresh();
    });
    addButton(">", 330, 238, [this] {
        m_settings.difficulty = (m_settings.difficulty + 1) % 10;
        refresh();
    });

    // Margen y longitud
    addLabel("Margen %", 60, 203, .4f);
    m_marginInput = TextInput::create(60.f, "0-100");
    m_marginInput->setCommonFilter(CommonFilter::Uint);
    m_marginInput->setMaxCharCount(3);
    m_marginInput->setString("50");
    m_marginInput->setPosition({135, 203});
    m_mainLayer->addChild(m_marginInput);

    addLabel("Largo", 205, 203, .4f);
    m_lengthInput = TextInput::create(60.f, "120");
    m_lengthInput->setCommonFilter(CommonFilter::Uint);
    m_lengthInput->setMaxCharCount(4);
    m_lengthInput->setString("120");
    m_lengthInput->setPosition({260, 203});
    m_mainLayer->addChild(m_lengthInput);

    auto unit = ButtonSprite::create("Bloques");
    unit->setScale(.5f);
    auto unitButton = CCMenuItemExt::createSpriteExtra(unit, [this, unit](auto) {
        m_settings.lengthInSeconds = !m_settings.lengthInSeconds;
        unit->setString(m_settings.lengthInSeconds ? "Segundos" : "Bloques");
    });
    unitButton->setPosition({332, 203});
    m_buttonMenu->addChild(unitButton);

    // Colores
    char const* names[3] = {"Principal", "Pulso", "Detalles"};
    for (int i = 0; i < 3; ++i) {
        float y = 167.f - i * 30.f;
        addLabel(names[i], 70, y, .4f);
        m_colorLabels[i] = addLabel("", 215, y, .4f);
        m_swatches[i] = CCSprite::createWithSpriteFrameName("GJ_colorBtn_001.png");
        if (m_swatches[i]) {
            m_swatches[i]->setScale(.5f);
            m_swatches[i]->setPosition({300, y});
            m_mainLayer->addChild(m_swatches[i]);
        }
        addButton("<", 140, y, [this, i] {
            m_colorIndex[i] = (m_colorIndex[i] + PRESET_COUNT - 1) % PRESET_COUNT;
            refresh();
        });
        addButton(">", 265, y, [this, i] {
            m_colorIndex[i] = (m_colorIndex[i] + 1) % PRESET_COUNT;
            refresh();
        });
    }

    // Parpadeo
    auto flash = ButtonSprite::create("Parpadeo: SI");
    flash->setScale(.5f);
    auto flashButton = CCMenuItemExt::createSpriteExtra(flash, [this, flash](auto) {
        m_settings.flashing = !m_settings.flashing;
        flash->setString(m_settings.flashing ? "Parpadeo: SI" : "Parpadeo: NO");
    });
    flashButton->setPosition({190, 68});
    m_buttonMenu->addChild(flashButton);

    addButton("Play / Generar", 190, 32, [this] { generate(); });
    refresh();
    return true;
}

void NCGeneratorPopup::refresh() {
    m_difficultyLabel->setString(displayName(m_settings.difficulty).c_str());
    for (int i = 0; i < 3; ++i) {
        auto const& preset = PRESETS[m_colorIndex[i]];
        m_colorLabels[i]->setString(preset.name);
        if (m_swatches[i]) m_swatches[i]->setColor(preset.color);
    }
}

void NCGeneratorPopup::generate() {
    m_settings.margin = std::clamp(
        numFromString<float>(m_marginInput->getString()).unwrapOr(50.f), 0.f, 100.f);
    m_settings.length = numFromString<float>(m_lengthInput->getString()).unwrapOr(120.f);
    m_settings.main = PRESETS[m_colorIndex[0]].color;
    m_settings.pulse = PRESETS[m_colorIndex[1]].color;
    m_settings.detail = PRESETS[m_colorIndex[2]].color;

    auto settings = m_settings; // copia: el popup se destruye al cerrar
    this->onClose(nullptr);

    auto count = NCBuilder::build(settings);
    if (count == 0) {
        Notification::create("No se pudo generar", NotificationIcon::Error)->show();
    } else {
        Notification::create(fmt::format("{} objetos creados", count), NotificationIcon::Success)->show();
    }
}

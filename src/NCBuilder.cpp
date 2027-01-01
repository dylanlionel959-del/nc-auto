#include "NCBuilder.hpp"
#include <algorithm>
#include <cmath>
#include <random>
#include <string>

using namespace geode::prelude;

namespace {
    // IDs de objetos
    constexpr int BLOCK = 1, SLOPE_45 = 289, SLOPE_STEEP = 291, D_BLOCK = 1755;
    constexpr int SAW_BIG = 1705, SAW_MED = 1706, SAW_SMALL = 1707;
    constexpr int WAVE_PORTAL = 660, MINI_PORTAL = 101, NORMAL_SIZE = 99;
    constexpr int GRAVITY_NORMAL = 10, GRAVITY_FLIP = 11;
    constexpr int COLOR_TRIGGER = 899, PULSE_TRIGGER = 1006;

    // Canales de color: 101-104 capas NC, 105 detalle
    constexpr int CH_LAYER = 101, CH_DETAIL = 105, CH_BG = 1000;

    constexpr float CELL = 30.f;
    constexpr int FLOOR_MIN = 4, FLOOR_MAX = 14, LAYERS = 4;

    struct Profile {
        int speedPortal;
        float unitsPerSec;
        float tightGap;              // hueco vertical con margen 0
        int minSeg, maxSeg;          // columnas entre cambios de direccion
        int sawChance;               // % por vertice
        int gravityEvery, miniEvery; // cada N segmentos (0 = nunca)
        bool fakePaths, spam;
    };

    constexpr Profile PROFILES[10] = {
        {200, 251.16f, 120.f, 6, 9,  5,  0, 0, false, false}, // Easy
        {201, 311.58f, 105.f, 5, 8, 10,  0, 0, false, false}, // Normal
        {201, 311.58f,  92.f, 4, 7, 20, 12, 0, false, false}, // Hard
        {201, 311.58f,  80.f, 3, 6, 40, 10, 9, false, false}, // Harder
        {202, 387.42f,  70.f, 3, 6, 50,  8, 7, false, false}, // Insane
        {202, 387.42f,  60.f, 2, 5, 60,  6, 7, true,  false}, // Easy Demon
        {203, 468.00f,  52.f, 2, 5, 70,  5, 6, true,  false}, // Medium Demon
        {203, 468.00f,  44.f, 2, 4, 75,  4, 5, true,  false}, // Hard Demon
        {203, 468.00f,  38.f, 2, 4, 80,  4, 4, true,  true }, // Insane Demon
        {1334, 576.0f,  32.f, 1, 3, 90,  3, 4, true,  true }, // Extreme Demon
    };

    struct Writer {
        std::string data;
        size_t count = 0;

        void add(int id, float x, float y, std::string const& extra = "") {
            data += fmt::format("1,{},2,{:.2f},3,{:.2f}{};", id, x, y, extra);
            ++count;
        }
    };

    std::string channel(int ch) {
        return fmt::format(",21,{},22,{}", ch, ch);
    }

    std::string rgb(ccColor3B c) {
        return fmt::format(",7,{},8,{},9,{}", c.r, c.g, c.b);
    }

    ccColor3B shade(ccColor3B c, float f) {
        return ccc3(GLubyte(c.r * f), GLubyte(c.g * f), GLubyte(c.b * f));
    }

    // Rampa de una columna. slope = 1 (45 grados) o 2 (Mini Wave).
    void addSlope(Writer& w, float x, float bottom, int slope, bool up, bool ceiling) {
        bool flipX, flipY;
        if (slope == 1) {
            flipX = ceiling ? up : !up;
            flipY = ceiling;
        } else {
            // 291 girado 90 grados (30 de ancho x 60 de alto)
            flipX = ceiling;
            flipY = (up != ceiling) || (!up && ceiling);
        }
        std::string extra = channel(CH_LAYER);
        if (flipX) extra += ",4,1";
        if (flipY) extra += ",5,1";
        if (slope == 2) extra += ",6,90";
        w.add(slope == 1 ? SLOPE_45 : SLOPE_STEEP, x, bottom + slope * CELL / 2, extra);
    }

    // Relleno en capas detras de una superficie
    void addFill(Writer& w, float x, float surface, bool ceiling) {
        for (int d = 1; d < LAYERS; ++d) {
            float y = ceiling ? surface + CELL * (d - .5f) : surface - CELL * (d - .5f);
            w.add(BLOCK, x, y, channel(CH_LAYER + d));
        }
    }

    void addTriggers(Writer& w, NCSettings const& s, Profile const& p, float startX, float endX) {
        constexpr float factors[LAYERS] = {1.f, .7f, .45f, .25f};
        float y = 1500.f;
        auto color = [&](int ch, ccColor3B c) {
            w.add(COLOR_TRIGGER, startX, y, rgb(c) + fmt::format(",10,0,23,{},35,1,36,1", ch));
            y += CELL;
        };
        for (int i = 0; i < LAYERS; ++i) color(CH_LAYER + i, shade(s.main, factors[i]));
        color(CH_DETAIL, s.detail);
        color(CH_BG, shade(s.main, .15f));

        if (!s.flashing) return;
        float step = p.unitsPerSec * .2f;
        int beat = 0;
        for (float x = startX + step; x < endX; x += step, ++beat) {
            auto pulse = [&](int ch, float ty, ccColor3B c) {
                w.add(PULSE_TRIGGER, x, ty,
                    rgb(c) + fmt::format(",45,0,46,0.05,47,0.15,48,0,51,{},52,0,36,1", ch));
            };
            pulse(CH_LAYER + beat % LAYERS, 1800.f, s.pulse);
            if (beat % 4 == 0) pulse(CH_BG, 1830.f, shade(s.pulse, .5f));
        }
    }

    std::string generate(NCSettings const& s, float startX, int startRow, size_t& count) {
        auto const& p = PROFILES[std::clamp(s.difficulty, 0, 9)];
        float gap = p.tightGap * (1.f + std::clamp(s.margin, 0.f, 100.f) / 100.f * .8f);

        float blocks = s.lengthInSeconds ? s.length * p.unitsPerSec / CELL : s.length;
        int columns = std::clamp(static_cast<int>(std::lround(blocks)), 20, 1000);

        std::mt19937 rng(std::random_device{}());
        auto random = [&](int a, int b) { return std::uniform_int_distribution<int>(a, b)(rng); };

        Writer w;
        int floorRow = std::clamp(startRow, FLOOR_MIN, FLOOR_MAX);
        int col = 0;

        // Tramo plano; los D-blocks permiten deslizar sin morir
        auto flat = [&](int n) {
            for (int i = 0; i < n; ++i, ++col) {
                float x = startX + (col + .5f) * CELL;
                float f = floorRow * CELL, c = f + gap;
                w.add(BLOCK, x, f - CELL / 2, channel(CH_LAYER));
                w.add(BLOCK, x, c + CELL / 2, channel(CH_LAYER));
                addFill(w, x, f - CELL, false);
                addFill(w, x, c + CELL, true);
                w.add(D_BLOCK, x, f + CELL / 2);
                w.add(D_BLOCK, x, c - CELL / 2);
            }
        };

        auto portal = [&](int id, std::string const& extra = "") {
            float x = startX + col * CELL;
            float y = floorRow * CELL + gap / 2;
            float scale = std::max(1.f, (gap + CELL) / 80.f);
            w.add(id, x, y, fmt::format(",32,{:.2f}{}", scale, extra));
        };

        ++col;
        portal(WAVE_PORTAL);
        portal(p.speedPortal, ",13,1");
        --col;
        flat(5);

        bool up = floorRow < (FLOOR_MIN + FLOOR_MAX) / 2;
        bool mini = false, flipped = false;
        int segment = 0, spamLeft = 0;

        while (col < columns) {
            ++segment;
            if (p.miniEvery && segment % p.miniEvery == 0) {
                mini = !mini;
                portal(mini ? MINI_PORTAL : NORMAL_SIZE);
            }
            if (p.gravityEvery && segment % p.gravityEvery == 0) {
                flipped = !flipped;
                portal(flipped ? GRAVITY_FLIP : GRAVITY_NORMAL);
            }
            // Rafagas cortas de spam, nunca continuas
            if (p.spam && spamLeft == 0 && segment % 11 == 0) spamLeft = 6;

            int slope = mini ? 2 : 1;
            int room = (up ? FLOOR_MAX - floorRow : floorRow - FLOOR_MIN) / slope;
            if (room < 1) {
                up = !up;
                room = (up ? FLOOR_MAX - floorRow : floorRow - FLOOR_MIN) / slope;
            }
            int len = spamLeft > 0 ? 1 : random(p.minSeg, p.maxSeg);
            if (spamLeft > 0) --spamLeft;
            len = std::min({len, room, columns - col});

            for (int i = 0; i < len; ++i, ++col) {
                int next = floorRow + (up ? slope : -slope);
                float x = startX + (col + .5f) * CELL;
                float bottom = std::min(floorRow, next) * CELL;
                float top = std::max(floorRow, next) * CELL;

                addSlope(w, x, bottom, slope, up, false);
                addSlope(w, x, bottom + gap, slope, up, true);
                addFill(w, x, bottom, false);
                addFill(w, x, top + gap, true);
                floorRow = next;
            }

            // Sierra detras de la pared, en el vertice: nunca invade el corredor
            if (col < columns && random(1, 100) <= p.sawChance) {
                int sizes[] = {SAW_BIG, SAW_MED, SAW_SMALL};
                float radii[] = {32.f, 22.f, 12.f};
                int k = random(0, 2);
                bool onFloor = !up; // alterna con la forma del vertice
                float depth = radii[k] * 2.4f + 2.f;
                float x = startX + col * CELL;
                float y = onFloor ? floorRow * CELL - depth : floorRow * CELL + gap + depth;
                if (y > 0) w.add(sizes[k], x, y, channel(CH_DETAIL) + ",25,10");
            }

            // Camino falso: solo decoracion (NoTouch) dentro de la pared
            if (p.fakePaths && segment % 5 == 0) {
                for (int i = 1; i <= 3; ++i) {
                    float x = startX + (col + i - .5f) * CELL;
                    float y = floorRow * CELL + (up ? gap + CELL * i : -CELL * i);
                    if (y > 0) w.add(BLOCK, x, y, channel(CH_DETAIL) + ",121,1,25,5");
                }
            }
            up = !up;
        }

        if (mini) portal(NORMAL_SIZE);
        if (flipped) portal(GRAVITY_NORMAL);
        flat(5);

        addTriggers(w, s, p, startX, startX + col * CELL);
        count = w.count;
        return w.data;
    }
}

size_t NCBuilder::build(NCSettings const& settings) {
    auto editor = LevelEditorLayer::get();
    if (!editor || !editor->m_objectLayer) return 0;

    auto layer = editor->m_objectLayer;
    float zoom = layer->getScale();
    if (zoom <= 0.f) return 0;

    auto win = CCDirector::get()->getWinSize();
    float camX = (win.width / 2 - layer->getPositionX()) / zoom;
    float camY = (win.height / 2 - layer->getPositionY()) / zoom;
    float startX = std::max(0.f, std::floor(camX / CELL) * CELL);
    int startRow = static_cast<int>(camY / CELL);

    size_t count = 0;
    auto data = generate(settings, startX, startRow, count);

    // Sin undo por objeto: se registra un unico paso para todo
    auto objects = editor->createObjectsFromString(data, true, false);
    if (!objects || objects->count() == 0) return 0;

    if (auto undo = UndoObject::createWithArray(objects, UndoCommand::Paste)) {
        editor->addToUndoList(undo, false);
    }
    if (editor->m_editorUI) editor->m_editorUI->updateButtons();
    return objects->count();
}

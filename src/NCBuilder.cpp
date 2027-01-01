#include "NCBuilder.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_map>

using namespace geode::prelude;

namespace RampID {
    constexpr int WAVE_PORTAL      = 660;
    constexpr int SPEED_3X_PORTAL  = 1334;
    constexpr int GRAVITY_FLIP     = 11;

    // Solo rampas/pendientes estilo Nine Circles (ajustables a tu build 2.2081)
    constexpr int RAMP_SUBIDA_45   = 1716;
    constexpr int RAMP_BAJADA_45   = 1717;
    constexpr int RAMP_ACENTO      = 1718;

    constexpr int PULSE_TRIGGER    = 1006;
}

StarConfig NCBuilder::getStarConfig(int stars) {
    switch (std::clamp(stars, 2, 10)) {
        case 2:  return { 2,  145.f, 90.f, 45.f, 10, 4, false };
        case 3:  return { 3,  132.f, 82.f, 48.f, 12, 4, false };
        case 4:  return { 4,  120.f, 75.f, 52.f, 14, 2, false };
        case 5:  return { 5,  108.f, 68.f, 56.f, 16, 2, false };
        case 6:  return { 6,  98.f,  62.f, 60.f, 18, 2, false };
        case 7:  return { 7,  88.f,  56.f, 64.f, 20, 1, false };
        case 8:  return { 8,  78.f,  52.f, 68.f, 24, 1, true  };
        case 9:  return { 9,  70.f,  48.f, 72.f, 28, 1, true  };
        case 10:
        default: return { 10, 62.f,  44.f, 76.f, 34, 1, true  };
    }
}

std::optional<float> NCBuilder::getCachedBPMForSong(int songID) {
    static const std::unordered_map<int, float> knownBPMs = {
        { 10585,  140.0f },
        { 503295, 128.0f },
        { 651191, 174.0f }
    };
    if (auto it = knownBPMs.find(songID); it != knownBPMs.end()) {
        return it->second;
    }
    return std::nullopt;
}

void NCBuilder::fetchBPMForSongAsync(
    int songID,
    float fallbackBPM,
    std::function<void(float bpm, bool fromRemote)> onComplete
) {
    if (songID <= 0) {
        if (onComplete) onComplete(fallbackBPM, false);
        return;
    }
    if (auto cached = getCachedBPMForSong(songID)) {
        if (onComplete) onComplete(*cached, false);
        return;
    }

    std::string url = fmt::format("https://tu-api.ejemplo/song-bpm?id={}", songID);
    auto req = web::WebRequest();
    async::spawn(req.get(url), [fallbackBPM, onComplete](web::WebResponse res) {
        float resolvedBPM = fallbackBPM;
        bool ok = false;

        if (res.ok()) {
            if (auto jsonRes = res.json(); jsonRes.isOk()) {
                auto json = jsonRes.unwrap();
                if (json.contains("bpm") && json["bpm"].isNumber()) {
                    float parsed = json["bpm"].as<float>().unwrapOr(fallbackBPM);
                    if (parsed >= 40.f && parsed <= 300.f) {
                        resolvedBPM = parsed;
                        ok = true;
                    }
                }
            }
        }

        Loader::get()->queueInMainThread([resolvedBPM, ok, onComplete]() {
            if (onComplete) onComplete(resolvedBPM, ok);
        });
    });
}

GameObject* NCBuilder::spawnRamp(LevelEditorLayer* editor, int objID, float x, float y, float rot) {
    auto obj = editor->createObject(objID, ccp(x, y), false);
    if (obj) obj->setRotation(rot);
    return obj;
}

void NCBuilder::applySongSync(LevelEditorLayer* editor, int songID, float bpm) {
    if (!editor || !editor->m_level) return;
    if (songID > 0) {
        editor->m_level->m_songID = songID;
        editor->m_level->m_audioTrack = 0;
    }
    (void)bpm;
}

void NCBuilder::placeStartPortals(LevelEditorLayer* editor, float x, float y) {
    spawnRamp(editor, RampID::SPEED_3X_PORTAL, x, y);
    spawnRamp(editor, RampID::WAVE_PORTAL, x + 45.f, y);
}

void NCBuilder::placePulseTrigger(
    LevelEditorLayer* editor,
    float x,
    float y,
    int targetID,
    float duration,
    float bpm
) {
    auto trig = spawnRamp(editor, RampID::PULSE_TRIGGER, x, y);
    if (!trig) return;

    if (auto effect = typeinfo_cast<EffectGameObject*>(trig)) {
        effect->m_targetColorID = targetID;
        effect->m_fadeInTime = std::max(0.02f, (60.f / std::max(60.f, bpm)) * 0.15f);
        effect->m_holdTime = duration * 0.5f;
        effect->m_fadeOutTime = duration * 0.5f;
    }
}

void NCBuilder::placeNCRampSegment(
    LevelEditorLayer* editor,
    float& cursorX,
    float& cursorY,
    StarConfig const& cfg,
    int stepIndex,
    NCBuildOptions const& opts
) {
    bool goingUp = (stepIndex % 2 == 0);
    float nextY = std::clamp(cursorY + (goingUp ? cfg.slopeRise : -cfg.slopeRise), 75.f, 420.f);
    int rampID = (nextY - cursorY >= 0.f) ? RampID::RAMP_SUBIDA_45 : RampID::RAMP_BAJADA_45;

    spawnRamp(editor, rampID, cursorX, cursorY - cfg.gapHeight * 0.5f);
    spawnRamp(editor, rampID, cursorX, cursorY + cfg.gapHeight * 0.5f);
    spawnRamp(editor, RampID::RAMP_ACENTO, cursorX + cfg.slopeRun * 0.5f, cursorY);

    if (cfg.alternateGravity && (stepIndex % 6 == 5)) {
        spawnRamp(editor, RampID::GRAVITY_FLIP, cursorX + cfg.slopeRun * 0.5f, nextY);
    }

    float secondsPerBeat = 60.f / std::max(60.f, opts.bpm);
    if (stepIndex % std::max(1, cfg.pulseInterval) == 0) {
        int col = (stepIndex / std::max(1, cfg.pulseInterval)) % 2 == 0
            ? opts.primaryColorID
            : opts.secondaryColorID;
        placePulseTrigger(editor, cursorX, 60.f, col, secondsPerBeat * 0.65f, opts.bpm);
    }

    cursorX += cfg.slopeRun;
    cursorY = nextY;
}

void NCBuilder::build(LevelEditorLayer* editor, NCBuildOptions const& opts) {
    if (!editor) return;

    auto cfg = getStarConfig(opts.stars);
    applySongSync(editor, opts.songID, opts.bpm);

    float cursorX = opts.startX;
    float cursorY = opts.baseY;

    placeStartPortals(editor, cursorX, cursorY);
    cursorX += 140.f;

    float beatsPerStep = (opts.stars >= 8) ? 0.5f : 1.0f;
    float pxPerBeat = (60.f / std::max(60.f, opts.bpm)) * 310.f;
    float stepSpacing = std::max(36.f, pxPerBeat * beatsPerStep);

    for (int i = 0; i < cfg.segments; ++i) {
        StarConfig scaled = cfg;
        scaled.slopeRun = stepSpacing;
        placeNCRampSegment(editor, cursorX, cursorY, scaled, i, opts);
    }

    editor->updateOptions();
}

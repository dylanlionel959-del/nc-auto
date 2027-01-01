#pragma once
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include <functional>
#include <optional>

struct StarConfig {
    int stars;
    float gapHeight;
    float slopeRun;
    float slopeRise;
    int segments;
    int pulseInterval;
    bool alternateGravity;
};

struct NCBuildOptions {
    int stars = 10;
    int songID = 0;
    float bpm = 140.0f;
    float startX = 300.0f;
    float baseY = 180.0f;
    int primaryColorID = 1;
    int secondaryColorID = 2;
};

class NCBuilder {
public:
    static StarConfig getStarConfig(int stars);
    static void applySongSync(LevelEditorLayer* editor, int songID, float bpm);
    static void build(LevelEditorLayer* editor, NCBuildOptions const& opts);

    static std::optional<float> getCachedBPMForSong(int songID);
    static void fetchBPMForSongAsync(
        int songID,
        float fallbackBPM,
        std::function<void(float bpm, bool fromRemote)> onComplete
    );

private:
    static GameObject* spawnRamp(LevelEditorLayer* editor, int objID, float x, float y, float rot = 0.f);
    static void placeStartPortals(LevelEditorLayer* editor, float x, float y);
    static void placeNCRampSegment(
        LevelEditorLayer* editor,
        float& cursorX,
        float& cursorY,
        StarConfig const& cfg,
        int stepIndex,
        NCBuildOptions const& opts
    );
    static void placePulseTrigger(LevelEditorLayer* editor, float x, float y, int targetID, float duration, float bpm);
};

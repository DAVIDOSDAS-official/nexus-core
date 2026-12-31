#pragma once

// A desktop theme folder, read and checked (0.2.38).
//
// The live wallpaper is one engine that draws whatever theme it is given.
// A theme is data only: two pictures and theme.json. Everything in it is
// checked here, before a picture is decoded or a number reaches the
// graphics chip, because a theme may one day come from somebody else.
// docs/SHOWCASE.md, "The theme folder", is the format in words.
//
// No theme is named in this code. Which one to fall back to is data too:
// the file "default" beside the theme folders.

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace nexus::system {

struct SceneColour {
    double red = 0.0;    // 0 to 1
    double green = 0.0;
    double blue = 0.0;
};

struct SceneTheme {
    std::string name;    // for people; plain text
    std::string author;  // who made the pictures
    std::string licence; // such as CC-BY-SA-4.0
    std::string scene;   // file names inside the folder
    std::string depth;

    double eyeX = 0.5;       // part of the picture's width, 0 left
    double eyeY = 0.5;       // part of the picture's height, 0 top
    double eyeRadius = 0.1;  // part of the picture's height

    SceneColour glow;
    SceneColour beam;
    SceneColour sparks;
    SceneColour fog;
    SceneColour fogNearEye;
    SceneColour rain;
    std::array<SceneColour, 2> drones;

    double fogAmount = 0.0;      // 0 none, 1 as designed, 2 most
    double rainAmount = 0.0;
    double beamAmount = 0.0;
    double flickerAmount = 0.0;  // lamps in the picture, 0 to 1
    double rippleAmount = 0.0;   // wet ground, 0 to 2
    int droneCount = 0;          // 0 to 12
    int sparkCount = 0;          // 0 to 24
};

struct SceneThemeResult {
    std::optional<SceneTheme> theme;
    std::string error;   // empty when there is a theme
};

struct PictureSize {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

// A folder name: a-z, 0-9 and '-', at most 32, not starting with '-'.
bool isSceneThemeId(const std::string& id);

// theme.json. Every field is required and no other is accepted, so a
// misspelt field is an error and not a silent default.
SceneThemeResult parseSceneTheme(const std::string& json);

// Width and height from the first bytes of a JPEG or PNG file, without
// decoding it: a small file can claim a picture that fills the memory.
std::optional<PictureSize> pictureSize(const std::string& bytes);

// Why these two sizes cannot be used together; empty when they can.
std::string scenePictureProblem(PictureSize scene, PictureSize depth);

struct LoadedSceneTheme {
    std::string id;                  // the folder used; empty: none works
    SceneTheme theme;
    PictureSize sceneSize;
    std::filesystem::path scenePath;
    std::filesystem::path depthPath;
    std::string problem;             // why the one asked for is not used
};

// One folder, with no fallback. On failure id is empty and problem says
// why.
LoadedSceneTheme loadSceneTheme(const std::filesystem::path& root,
                                const std::string& id);

// The theme asked for, or else the one named in root/default. An empty
// id asks for the default one.
LoadedSceneTheme loadSceneThemeOrDefault(const std::filesystem::path& root,
                                         const std::string& id);

struct SceneThemeEntry {
    std::string id;
    std::string name;
    std::string author;
    std::string licence;
};

// Every theme in root that passes all checks, by name.
std::vector<SceneThemeEntry> listSceneThemes(
    const std::filesystem::path& root);

}  // namespace nexus::system

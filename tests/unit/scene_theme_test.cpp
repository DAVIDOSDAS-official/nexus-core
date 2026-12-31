#include <gtest/gtest.h>

#include <nexus/system/scene_theme.hpp>

#include <sys/stat.h>
#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

using namespace nexus::system;
namespace fs = std::filesystem;

namespace {

const char* kGood = R"({
  "format": 1, "name": "Test 1", "author": "A. Person",
  "licence": "CC-BY-SA-4.0", "scene": "scene.png", "depth": "depth.png",
  "eye": {"x": 0.25, "y": 0.75, "radius": 0.1},
  "colours": {"glow": "#ff0080", "beam": "#000000", "sparks": "#ffffff",
    "fog": "#102030", "fog-near-eye": "#102030", "rain": "#102030",
    "drones": ["#ff0000", "#00FF00"]},
  "amounts": {"fog": 0.5, "rain": 0, "drones": 3, "sparks": 0, "beam": 2,
    "flicker": 1, "ripple": 1}
})";

std::string changed(const std::string& from, const std::string& to) {
    std::string text = kGood;
    const auto at = text.find(from);
    EXPECT_NE(at, std::string::npos) << from;
    if (at == std::string::npos) {
        return {};
    }
    return text.replace(at, from.size(), to);
}

std::string number(std::uint32_t value, int bytes) {
    std::string out;
    for (int i = bytes - 1; i >= 0; --i) {
        out += static_cast<char>((value >> (8 * i)) & 0xFF);
    }
    return out;
}

// Only the start of a PNG: enough for its size, not a real picture.
std::string png(std::uint32_t width, std::uint32_t height) {
    return std::string("\x89PNG\r\n\x1a\n", 8) + number(13, 4) + "IHDR" +
           number(width, 4) + number(height, 4) + std::string(5, '\0');
}

std::string jpeg(std::uint32_t width, std::uint32_t height) {
    return std::string("\xFF\xD8\xFF\xE0", 4) + number(6, 2) + "JFIF" +
           std::string("\xFF\xC2", 2) + number(11, 2) + "\x08" +
           number(height, 2) + number(width, 2) + std::string(4, '\x01');
}

class SceneThemeFolder : public ::testing::Test {
protected:
    void SetUp() override {
        root = fs::temp_directory_path() /
               ("nexus-scene-" + std::to_string(::getpid()) + "-" +
                ::testing::UnitTest::GetInstance()
                    ->current_test_info()->name());
        fs::remove_all(root);
        make("fallback", kGood);
        write(root / "default", "fallback\n");
    }
    void TearDown() override { fs::remove_all(root); }

    static void write(const fs::path& file, const std::string& text) {
        std::ofstream(file, std::ios::binary) << text;
    }
    void make(const std::string& id, const std::string& json) {
        fs::create_directories(root / id);
        write(root / id / "theme.json", json);
        write(root / id / "scene.png", png(1920, 1080));
        write(root / id / "depth.png", png(960, 540));
    }
    void expectFallback(const std::string& id) {
        const auto loaded = loadSceneThemeOrDefault(root, id);
        EXPECT_EQ(loaded.id, "fallback") << id;
        EXPECT_FALSE(loaded.problem.empty()) << id;
    }
    fs::path root;
};

}  // namespace

TEST(SceneThemeTest, ReadsEveryValue) {
    const auto result = parseSceneTheme(kGood);
    ASSERT_TRUE(result.theme) << result.error;
    EXPECT_EQ(result.theme->name, "Test 1");
    EXPECT_EQ(result.theme->author, "A. Person");
    EXPECT_EQ(result.theme->licence, "CC-BY-SA-4.0");
    EXPECT_EQ(result.theme->scene, "scene.png");
    EXPECT_DOUBLE_EQ(result.theme->eyeX, 0.25);
    EXPECT_DOUBLE_EQ(result.theme->eyeY, 0.75);
    EXPECT_DOUBLE_EQ(result.theme->eyeRadius, 0.1);
    EXPECT_DOUBLE_EQ(result.theme->glow.red, 1.0);
    EXPECT_DOUBLE_EQ(result.theme->glow.green, 0.0);
    EXPECT_NEAR(result.theme->glow.blue, 128 / 255.0, 1e-9);
    EXPECT_DOUBLE_EQ(result.theme->drones[1].green, 1.0);
    EXPECT_DOUBLE_EQ(result.theme->fogAmount, 0.5);
    EXPECT_EQ(result.theme->droneCount, 3);
}

TEST(SceneThemeTest, ValuesOutsideTheirRangeAreRefused) {
    const std::vector<std::pair<std::string, std::string>> cases = {
        {"\"x\": 0.25", "\"x\": 1.01"},
        {"\"y\": 0.75", "\"y\": -0.01"},
        {"\"radius\": 0.1", "\"radius\": 0"},
        {"\"radius\": 0.1", "\"radius\": 1e999"},
        {"\"fog\": 0.5", "\"fog\": 2.1"},
        {"\"fog\": 0.5", "\"fog\": \"1\""},
        {"\"rain\": 0,", "\"rain\": null,"},
        {"\"drones\": 3", "\"drones\": 13"},
        {"\"drones\": 3", "\"drones\": 2.5"},
        {"\"sparks\": 0", "\"sparks\": 25"},
        {"\"flicker\": 1", "\"flicker\": 1.5"},
        {"#ff0080", "#ff008"},
        {"#ff0080", "red"},
        {"#ff0080", "#ff00zz"},
        {"[\"#ff0000\", \"#00FF00\"]", "[\"#ff0000\"]"},
        {"\"format\": 1", "\"format\": 2"},
    };
    for (const auto& [from, to] : cases) {
        const auto result = parseSceneTheme(changed(from, to));
        EXPECT_FALSE(result.theme) << to;
        EXPECT_FALSE(result.error.empty()) << to;
    }
}

TEST(SceneThemeTest, AThemeMustSayItsAuthorAndLicence) {
    const std::vector<std::pair<std::string, std::string>> cases = {
        {"\"author\": \"A. Person\",", ""},
        {"\"licence\": \"CC-BY-SA-4.0\",", ""},
        {"\"A. Person\"", "\"\""},
        {"\"CC-BY-SA-4.0\"", "\"\""},
        {"\"CC-BY-SA-4.0\"", "4"},
        {"\"CC-BY-SA-4.0\"", "\"<b>free</b>\""},
    };
    for (const auto& [from, to] : cases) {
        const auto result = parseSceneTheme(changed(from, to));
        EXPECT_FALSE(result.theme) << from << " -> " << to;
        EXPECT_FALSE(result.error.empty()) << from << " -> " << to;
    }
}

TEST(SceneThemeTest, MissingAndUnknownFieldsAreRefused) {
    EXPECT_FALSE(parseSceneTheme(changed("\"rain\": 0,", "")).theme);
    EXPECT_FALSE(
        parseSceneTheme(changed("\"rain\": 0,", "\"rian\": 0,")).theme);
    EXPECT_FALSE(parseSceneTheme("").theme);
    EXPECT_FALSE(parseSceneTheme("[]").theme);
    EXPECT_FALSE(parseSceneTheme("{").theme);
}

// Data only: there is no field that could name code.
TEST(SceneThemeTest, AThemeCannotNameAShaderScriptOrQml) {
    for (const char* field : {"shader", "script", "qml"}) {
        EXPECT_FALSE(parseSceneTheme(changed(
            "\"format\": 1", "\"format\": 1, \"" + std::string(field) +
                             "\": \"x\"")).theme) << field;
    }
    for (const char* name : {"scene.qml", "scene.svg", "scene.js", "scene",
                             ".png", "a.png.qsb", ""}) {
        EXPECT_FALSE(parseSceneTheme(changed("scene.png", name)).theme)
            << name;
    }
}

TEST(SceneThemeTest, PicturesArePlainNamesNotPaths) {
    for (const char* name : {"../a.png", "/etc/a.png", "a/b.png", "a..b.png",
                             "-a.png", "a b.png", "http://x/a.png",
                             "a\\u0000.png"}) {
        EXPECT_FALSE(parseSceneTheme(changed("scene.png", name)).theme)
            << name;
    }
}

TEST(SceneThemeTest, NamesAreShortPlainText) {
    EXPECT_FALSE(parseSceneTheme(changed("Test 1", "<b>x</b>")).theme);
    EXPECT_FALSE(parseSceneTheme(changed("Test 1", "")).theme);
    EXPECT_FALSE(
        parseSceneTheme(changed("Test 1", std::string(41, 'a'))).theme);
}

TEST(SceneThemeTest, ThemeIdsCannotLeaveTheFolder) {
    EXPECT_TRUE(isSceneThemeId("night-city-2"));
    for (const char* id : {"", ".", "..", "a/b", "../x", "-x", "Caps",
                           "a b", "a.b"}) {
        EXPECT_FALSE(isSceneThemeId(id)) << id;
    }
    EXPECT_FALSE(isSceneThemeId(std::string(33, 'a')));
}

TEST(SceneThemeTest, PictureSizeComesFromTheHeader) {
    const auto fromPng = pictureSize(png(1920, 1080));
    ASSERT_TRUE(fromPng);
    EXPECT_EQ(fromPng->width, 1920u);
    EXPECT_EQ(fromPng->height, 1080u);
    const auto fromJpeg = pictureSize(jpeg(3840, 2160));
    ASSERT_TRUE(fromJpeg);
    EXPECT_EQ(fromJpeg->width, 3840u);
    EXPECT_EQ(fromJpeg->height, 2160u);
}

TEST(SceneThemeTest, CutOffPicturesHaveNoSize) {
    const std::string whole = jpeg(3840, 2160);
    for (std::size_t length = 0; length < 19; ++length) {
        EXPECT_FALSE(pictureSize(whole.substr(0, length))) << length;
    }
    EXPECT_FALSE(pictureSize(png(1920, 1080).substr(0, 23)));
    EXPECT_FALSE(pictureSize("<svg width='1920' height='1080'/>"));
    EXPECT_FALSE(pictureSize(std::string("\xFF\xD8\xFF\xE0\x00\x00", 6)));
}

TEST(SceneThemeTest, PictureSizesHaveLimits) {
    EXPECT_EQ(scenePictureProblem({1920, 1080}, {960, 540}), "");
    EXPECT_EQ(scenePictureProblem({3840, 2160}, {1920, 1080}), "");
    EXPECT_NE(scenePictureProblem({640, 360}, {640, 360}), "");
    EXPECT_NE(scenePictureProblem({60000, 60000}, {960, 540}), "");
    EXPECT_NE(scenePictureProblem({1920, 1080}, {0, 0}), "");
    EXPECT_NE(scenePictureProblem({1920, 1080}, {60000, 33750}), "");
    EXPECT_NE(scenePictureProblem({1920, 1080}, {960, 600}), "");
    EXPECT_NE(scenePictureProblem({1280, 1280}, {640, 640}), "");
}

TEST_F(SceneThemeFolder, AGoodThemeIsUsed) {
    make("mine", kGood);
    const auto loaded = loadSceneThemeOrDefault(root, "mine");
    EXPECT_EQ(loaded.id, "mine");
    EXPECT_EQ(loaded.problem, "");
    EXPECT_EQ(loaded.scenePath, root / "mine" / "scene.png");
    EXPECT_EQ(loaded.sceneSize.width, 1920u);
}

TEST_F(SceneThemeFolder, NoChoiceGivesTheDefaultWithoutAProblem) {
    const auto loaded = loadSceneThemeOrDefault(root, "");
    EXPECT_EQ(loaded.id, "fallback");
    EXPECT_EQ(loaded.problem, "");
}

TEST_F(SceneThemeFolder, ABrokenThemeFallsBackAndSaysWhy) {
    expectFallback("missing");
    expectFallback("../fallback");
    make("bad-value", changed("\"fog\": 0.5", "\"fog\": 9"));
    expectFallback("bad-value");
    make("no-picture", kGood);
    fs::remove(root / "no-picture" / "depth.png");
    expectFallback("no-picture");
    make("huge-picture", kGood);
    write(root / "huge-picture" / "scene.png", png(60000, 33750));
    expectFallback("huge-picture");
    make("not-a-picture", kGood);
    write(root / "not-a-picture" / "scene.png", "hello");
    expectFallback("not-a-picture");
}

TEST_F(SceneThemeFolder, ALinkOutOfTheFolderIsRefused) {
    make("link", kGood);
    fs::remove(root / "link" / "scene.png");
    fs::create_symlink(root / "fallback" / "scene.png",
                       root / "link" / "scene.png");
    expectFallback("link");
}

// Opening a pipe would hang the desktop, so it is refused unopened.
TEST_F(SceneThemeFolder, APipeIsRefusedWithoutOpeningIt) {
    make("pipe", kGood);
    const fs::path file = root / "pipe" / "theme.json";
    fs::remove(file);
    ASSERT_EQ(::mkfifo(file.c_str(), 0600), 0);
    expectFallback("pipe");
}

TEST_F(SceneThemeFolder, ABrokenDefaultGivesNoThemeAndBothReasons) {
    write(root / "default", "gone\n");
    const auto loaded = loadSceneThemeOrDefault(root, "missing");
    EXPECT_EQ(loaded.id, "");
    EXPECT_NE(loaded.problem.find("default theme"), std::string::npos);
    fs::remove(root / "default");
    EXPECT_EQ(loadSceneThemeOrDefault(root, "").id, "");
}

TEST_F(SceneThemeFolder, TheListHasOnlyThemesThatWork) {
    make("mine", changed("Test 1", "Another"));
    make("broken", "{}");
    const auto themes = listSceneThemes(root);
    ASSERT_EQ(themes.size(), 2u);
    EXPECT_EQ(themes[0].name, "Another");
    EXPECT_EQ(themes[1].id, "fallback");
    EXPECT_TRUE(listSceneThemes(root / "nowhere").empty());
}

// The themes in the repository, as the image ships them.
TEST(SceneThemeShipped, EveryThemeAndTheDefaultWork) {
    const fs::path root = fs::path(NEXUS_SOURCE_DIR) / "image" / "themes";
    int seen = 0;
    for (const auto& entry : fs::directory_iterator(root)) {
        if (!entry.is_directory()) {
            continue;
        }
        const auto loaded =
            loadSceneTheme(root, entry.path().filename().string());
        EXPECT_EQ(loaded.problem, "") << entry.path();
        ++seen;
    }
    EXPECT_GT(seen, 0);
    const auto fallback = loadSceneThemeOrDefault(root, "");
    EXPECT_NE(fallback.id, "") << fallback.problem;
}

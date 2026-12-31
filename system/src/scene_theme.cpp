#include <nexus/system/scene_theme.hpp>

#include <nexus/system/json.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <set>
#include <system_error>

namespace nexus::system {
namespace {

namespace fs = std::filesystem;

constexpr std::uintmax_t kLargestThemeFile = 64 * 1024;
constexpr std::uintmax_t kLargestPictureFile = 24 * 1024 * 1024;
// JPEG keeps its size after any embedded preview or colour profile.
constexpr std::size_t kPictureHeader = 1024 * 1024;
constexpr std::size_t kMostThemes = 64;

// Collects the first problem; later ones do not replace it.
class Reader {
public:
    explicit Reader(std::string& error) : error_(error) {}

    // Exactly these fields: a missing one and an unknown one are errors.
    bool object(const JsonValue& value, const std::string& what,
                const std::set<std::string>& names) {
        if (!value.isObject()) {
            return fail(what + " is missing or is not a group of fields");
        }
        for (const auto& name : names) {
            if (value.fields.find(name) == value.fields.end()) {
                return fail(what + " has no \"" + name + "\"");
            }
        }
        for (const auto& field : value.fields) {
            if (names.find(field.first) == names.end()) {
                // The name itself is not repeated: it is somebody else's
                // text and may be long or odd.
                return fail(what + " has a field this version does not know");
            }
        }
        return true;
    }

    double number(const JsonValue& value, const std::string& what,
                  double least, double most) {
        // Written so that a value that is not a number fails too.
        if (!value.isNumber() || !std::isfinite(value.number) ||
            !(value.number >= least && value.number <= most)) {
            fail(what + " is not a number in its allowed range");
            return least;
        }
        return value.number;
    }

    int count(const JsonValue& value, const std::string& what, int most) {
        const double read = number(value, what, 0, most);
        if (read != std::floor(read)) {
            fail(what + " is not a whole number");
            return 0;
        }
        return static_cast<int>(read);
    }

    SceneColour colour(const JsonValue& value, const std::string& what) {
        const std::string& text = value.text;
        const auto digit = [](char c) {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        };
        bool good = value.isString() && text.size() == 7 && text[0] == '#';
        for (std::size_t i = 1; good && i < 7; ++i) {
            good = digit(text[i]) >= 0;
        }
        if (!good) {
            fail(what + " is not a colour like #ff7a1e");
            return {};
        }
        const auto part = [&](std::size_t at) {
            return (digit(text[at]) * 16 + digit(text[at + 1])) / 255.0;
        };
        return {part(1), part(3), part(5)};
    }

    // A picture beside theme.json: a plain name, never a path.
    std::string picture(const JsonValue& value, const std::string& what) {
        const std::string& text = value.text;
        const auto ends = [&](const std::string& end) {
            return text.size() > end.size() &&
                   text.compare(text.size() - end.size(), end.size(), end) ==
                       0;
        };
        const bool plain =
            value.isString() && !text.empty() && text.size() <= 64 &&
            std::all_of(text.begin(), text.end(), [](char c) {
                return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                       c == '-' || c == '.';
            });
        if (!plain || text[0] == '.' || text[0] == '-' ||
            text.find("..") != std::string::npos ||
            !(ends(".jpg") || ends(".png"))) {
            fail(what + " is not a plain .jpg or .png file name");
            return {};
        }
        return text;
    }

    // Short plain text for people. With dots for a licence or an author:
    // "CC-BY-SA-4.0".
    std::string label(const JsonValue& value, const std::string& what,
                      bool dots = false) {
        const bool good =
            value.isString() && !value.text.empty() &&
            value.text.size() <= 40 &&
            std::all_of(value.text.begin(), value.text.end(), [dots](char c) {
                return (dots && c == '.') ||
                       (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == ' ' || c == '-';
            });
        if (!good) {
            fail(what + " may have only letters, digits, spaces" +
                 (dots ? ", '.'" : "") + " and '-', at most 40");
            return {};
        }
        return value.text;
    }

    bool fail(const std::string& why) {
        if (error_.empty()) {
            error_ = why;
        }
        return false;
    }

private:
    std::string& error_;
};

std::uint32_t bigEndian(const std::string& bytes, std::size_t at,
                        std::size_t count) {
    std::uint32_t value = 0;
    for (std::size_t i = 0; i < count; ++i) {
        value = (value << 8) | static_cast<unsigned char>(bytes[at + i]);
    }
    return value;
}

std::optional<PictureSize> pngSize(const std::string& bytes) {
    static const std::string kSignature("\x89PNG\r\n\x1a\n", 8);
    if (bytes.size() < 24 || bytes.compare(0, 8, kSignature) != 0 ||
        bytes.compare(12, 4, "IHDR") != 0) {
        return std::nullopt;
    }
    return PictureSize{bigEndian(bytes, 16, 4), bigEndian(bytes, 20, 4)};
}

std::optional<PictureSize> jpegSize(const std::string& bytes) {
    const auto byte = [&](std::size_t at) {
        return static_cast<unsigned char>(bytes[at]);
    };
    if (bytes.size() < 4 || byte(0) != 0xFF || byte(1) != 0xD8) {
        return std::nullopt;
    }
    std::size_t at = 2;
    while (at + 4 <= bytes.size()) {
        if (byte(at) != 0xFF) {
            return std::nullopt;
        }
        const unsigned marker = byte(at + 1);
        if (marker == 0xFF) {   // padding
            ++at;
            continue;
        }
        // The picture data starts here: no size came before it.
        if (marker == 0xDA || marker == 0xD9) {
            return std::nullopt;
        }
        const std::size_t length = bigEndian(bytes, at + 2, 2);
        if (length < 2) {
            return std::nullopt;
        }
        const bool frame = marker >= 0xC0 && marker <= 0xCF &&
                           marker != 0xC4 && marker != 0xC8 && marker != 0xCC;
        if (frame) {
            if (length < 7 || at + 9 > bytes.size()) {
                return std::nullopt;
            }
            return PictureSize{bigEndian(bytes, at + 7, 2),
                               bigEndian(bytes, at + 5, 2)};
        }
        at += 2 + length;
    }
    return std::nullopt;
}

// An ordinary file inside its own folder, not too large. A link that
// leads out of the folder, a pipe or a device is refused unread.
std::string fileProblem(const fs::path& folder, const fs::path& file,
                        std::uintmax_t largest) {
    std::error_code error;
    const fs::path home = fs::canonical(folder, error);
    if (error) {
        return "the theme folder is missing";
    }
    const std::string name = file.filename().string();
    const fs::path real = fs::canonical(file, error);
    if (error) {
        return name + " is missing";
    }
    if (real.parent_path() != home) {
        return name + " leads out of the theme folder";
    }
    if (!fs::is_regular_file(real, error) || error) {
        return name + " is not an ordinary file";
    }
    const auto size = fs::file_size(real, error);
    if (error || size > largest) {
        return name + " is too large";
    }
    return {};
}

std::optional<std::string> readStart(const fs::path& file, std::size_t most) {
    std::ifstream in(file, std::ios::binary);
    if (!in) {
        return std::nullopt;
    }
    std::string bytes(most, '\0');
    in.read(bytes.data(), static_cast<std::streamsize>(most));
    bytes.resize(static_cast<std::size_t>(in.gcount()));
    return bytes;
}

}  // namespace

bool isSceneThemeId(const std::string& id) {
    return !id.empty() && id.size() <= 32 && id[0] != '-' &&
           std::all_of(id.begin(), id.end(), [](char c) {
               return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                      c == '-';
           });
}

SceneThemeResult parseSceneTheme(const std::string& json) {
    SceneThemeResult result;
    if (json.size() > kLargestThemeFile) {
        result.error = "theme.json is too large";
        return result;
    }
    const JsonResult read = parseJson(json);
    if (!read.error.empty()) {
        result.error = "theme.json is not valid JSON";
        return result;
    }
    const JsonValue& root = read.value;
    Reader check(result.error);
    // The format first: a later one may have fields this version lacks,
    // and "made for a later version" says more than "unknown field".
    if (!root.isObject() || !root["format"].isNumber() ||
        root["format"].number != 1.0) {
        result.error = "theme.json is not format 1, the one this version reads";
        return result;
    }
    if (!check.object(root, "theme.json",
                      {"format", "name", "author", "licence", "scene", "depth", "eye", "colours",
                       "amounts"}) ||
        !check.object(root["eye"], "eye", {"x", "y", "radius"}) ||
        !check.object(root["colours"], "colours",
                      {"glow", "beam", "sparks", "fog", "fog-near-eye",
                       "rain", "drones"}) ||
        !check.object(root["amounts"], "amounts",
                      {"fog", "rain", "drones", "sparks", "beam", "flicker",
                       "ripple"})) {
        return result;
    }

    SceneTheme theme;
    theme.name = check.label(root["name"], "name");
    theme.author = check.label(root["author"], "author", true);
    theme.licence = check.label(root["licence"], "licence", true);
    theme.scene = check.picture(root["scene"], "scene");
    theme.depth = check.picture(root["depth"], "depth");

    const JsonValue& eye = root["eye"];
    theme.eyeX = check.number(eye["x"], "eye x", 0.0, 1.0);
    theme.eyeY = check.number(eye["y"], "eye y", 0.0, 1.0);
    theme.eyeRadius = check.number(eye["radius"], "eye radius", 0.02, 0.25);

    const JsonValue& colours = root["colours"];
    theme.glow = check.colour(colours["glow"], "colour glow");
    theme.beam = check.colour(colours["beam"], "colour beam");
    theme.sparks = check.colour(colours["sparks"], "colour sparks");
    theme.fog = check.colour(colours["fog"], "colour fog");
    theme.fogNearEye =
        check.colour(colours["fog-near-eye"], "colour fog-near-eye");
    theme.rain = check.colour(colours["rain"], "colour rain");
    const JsonValue& drones = colours["drones"];
    if (!drones.isArray() || drones.items.size() != 2) {
        check.fail("colour drones is not a list of two colours");
    } else {
        theme.drones[0] = check.colour(drones.items[0], "colour drones");
        theme.drones[1] = check.colour(drones.items[1], "colour drones");
    }

    const JsonValue& amounts = root["amounts"];
    theme.fogAmount = check.number(amounts["fog"], "amount fog", 0.0, 2.0);
    theme.rainAmount = check.number(amounts["rain"], "amount rain", 0.0, 2.0);
    theme.beamAmount = check.number(amounts["beam"], "amount beam", 0.0, 2.0);
    theme.flickerAmount =
        check.number(amounts["flicker"], "amount flicker", 0.0, 1.0);
    theme.rippleAmount =
        check.number(amounts["ripple"], "amount ripple", 0.0, 2.0);
    theme.droneCount = check.count(amounts["drones"], "amount drones", 12);
    theme.sparkCount = check.count(amounts["sparks"], "amount sparks", 24);

    if (result.error.empty()) {
        result.theme = theme;
    }
    return result;
}

std::optional<PictureSize> pictureSize(const std::string& bytes) {
    const auto png = pngSize(bytes);
    return png ? png : jpegSize(bytes);
}

std::string scenePictureProblem(PictureSize scene, PictureSize depth) {
    if (scene.width < 1280 || scene.height < 720 || scene.width > 7680 ||
        scene.height > 4320) {
        return "the scene picture must be between 1280x720 and 7680x4320";
    }
    if (depth.width < 320 || depth.height < 180 || depth.width > 7680 ||
        depth.height > 4320) {
        return "the depth picture must be between 320x180 and 7680x4320";
    }
    const double sceneShape = static_cast<double>(scene.width) / scene.height;
    const double depthShape = static_cast<double>(depth.width) / depth.height;
    if (sceneShape < 1.3 || sceneShape > 3.6) {
        return "the scene picture is too narrow or too wide";
    }
    // One pixel of rounding in a small depth picture is under 1%.
    if (std::fabs(sceneShape / depthShape - 1.0) > 0.01) {
        return "the scene and depth pictures do not have the same shape";
    }
    return {};
}

LoadedSceneTheme loadSceneTheme(const std::filesystem::path& root,
                                const std::string& id) {
    LoadedSceneTheme loaded;
    if (!isSceneThemeId(id)) {
        loaded.problem = "that is not a theme name";
        return loaded;
    }
    const fs::path folder = root / id;
    const fs::path file = folder / "theme.json";
    loaded.problem = fileProblem(folder, file, kLargestThemeFile);
    if (!loaded.problem.empty()) {
        return loaded;
    }
    const auto text = readStart(file, kLargestThemeFile);
    if (!text) {
        loaded.problem = "theme.json cannot be read";
        return loaded;
    }
    const SceneThemeResult parsed = parseSceneTheme(*text);
    if (!parsed.theme) {
        loaded.problem = parsed.error;
        return loaded;
    }

    PictureSize sizes[2];
    const fs::path pictures[2] = {folder / parsed.theme->scene,
                                  folder / parsed.theme->depth};
    for (int i = 0; i < 2; ++i) {
        loaded.problem = fileProblem(folder, pictures[i], kLargestPictureFile);
        if (!loaded.problem.empty()) {
            return loaded;
        }
        const auto start = readStart(pictures[i], kPictureHeader);
        const auto size = start ? pictureSize(*start) : std::nullopt;
        if (!size) {
            loaded.problem = pictures[i].filename().string() +
                             " is not a JPEG or PNG picture";
            return loaded;
        }
        sizes[i] = *size;
    }
    loaded.problem = scenePictureProblem(sizes[0], sizes[1]);
    if (!loaded.problem.empty()) {
        return loaded;
    }

    loaded.id = id;
    loaded.theme = *parsed.theme;
    loaded.sceneSize = sizes[0];
    loaded.scenePath = pictures[0];
    loaded.depthPath = pictures[1];
    return loaded;
}

LoadedSceneTheme loadSceneThemeOrDefault(const std::filesystem::path& root,
                                         const std::string& id) {
    std::string problem;
    if (!id.empty()) {
        LoadedSceneTheme asked = loadSceneTheme(root, id);
        if (!asked.id.empty()) {
            return asked;
        }
        problem = asked.problem;
    }

    std::string name;
    std::error_code error;
    if (fs::is_regular_file(root / "default", error) && !error) {
        name = readStart(root / "default", 64).value_or("");
    }
    while (!name.empty() && (name.back() == '\n' || name.back() == '\r')) {
        name.pop_back();
    }

    LoadedSceneTheme fallback = loadSceneTheme(root, name);
    if (fallback.id.empty()) {
        const std::string why = "the default theme: " + fallback.problem;
        fallback.problem = problem.empty() ? why : problem + "; " + why;
    } else {
        fallback.problem = problem;
    }
    return fallback;
}

std::vector<SceneThemeEntry> listSceneThemes(
    const std::filesystem::path& root) {
    std::vector<SceneThemeEntry> found;
    std::error_code error;
    fs::directory_iterator entry(root, error);
    for (; !error && entry != fs::directory_iterator();
         entry.increment(error)) {
        const LoadedSceneTheme loaded =
            loadSceneTheme(root, entry->path().filename().string());
        if (!loaded.id.empty()) {
            found.push_back({loaded.id, loaded.theme.name,
                             loaded.theme.author, loaded.theme.licence});
        }
        if (found.size() == kMostThemes) {
            break;
        }
    }
    std::sort(found.begin(), found.end(),
              [](const auto& a, const auto& b) {
                  return a.name != b.name ? a.name < b.name : a.id < b.id;
              });
    return found;
}

}  // namespace nexus::system

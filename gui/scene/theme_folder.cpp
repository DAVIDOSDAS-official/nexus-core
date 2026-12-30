#include "theme_folder.hpp"

#include <nexus/system/scene_theme.hpp>

#include <QColor>
#include <QVector2D>
#include <QVector3D>

#include <algorithm>
#include <array>

namespace ns = nexus::system;

namespace {

QColor colour(const ns::SceneColour& c) {
    return QColor::fromRgbF(static_cast<float>(c.red),
                            static_cast<float>(c.green),
                            static_cast<float>(c.blue));
}

// Lamps in the picture have the glow's colour. The strongest part of it
// minus the weakest tells them from grey concrete, whatever the colour.
QVector3D lampAxis(const ns::SceneColour& glow) {
    const std::array<double, 3> parts = {glow.red, glow.green, glow.blue};
    const auto most = std::max_element(parts.begin(), parts.end());
    const auto least = std::min_element(parts.begin(), parts.end());
    QVector3D axis;
    axis[static_cast<int>(most - parts.begin())] += 1.0F;
    axis[static_cast<int>(least - parts.begin())] -= 1.0F;
    return axis;
}

}  // namespace

ThemeFolder::ThemeFolder(QObject* parent)
    : QObject(parent), root_(QStringLiteral("/usr/share/nexus/themes")) {}

void ThemeFolder::componentComplete() {
    complete_ = true;
    load(wanted_);
}

QVariantList ThemeFolder::themes() const {
    QVariantList list;
    for (const auto& entry : ns::listSceneThemes(root_.toStdString())) {
        list.append(QVariantMap{
            {QStringLiteral("id"), QString::fromStdString(entry.id)},
            {QStringLiteral("name"), QString::fromStdString(entry.name)},
            {QStringLiteral("author"), QString::fromStdString(entry.author)},
            {QStringLiteral("licence"),
             QString::fromStdString(entry.licence)}});
    }
    return list;
}

void ThemeFolder::setRoot(const QString& root) {
    if (root != root_) {
        root_ = root;
        load(wanted_);
    }
}

void ThemeFolder::setWanted(const QString& wanted) {
    if (wanted != wanted_) {
        wanted_ = wanted;
        load(wanted_);
    }
}

void ThemeFolder::pictureFailed() {
    const QString why = QStringLiteral("a picture is damaged");
    const auto fallback =
        ns::loadSceneThemeOrDefault(root_.toStdString(), std::string());
    if (used_.isEmpty() || used_ == QString::fromStdString(fallback.id)) {
        // Already the default one: nothing is left to fall back to.
        used_.clear();
        scene_.clear();
        depth_.clear();
        values_.clear();
        problem_ = why;
        emit changed();
        return;
    }
    load({}, why);
}

void ThemeFolder::load(const QString& id, const QString& earlierProblem) {
    if (!complete_) {
        return;
    }
    const ns::LoadedSceneTheme loaded = ns::loadSceneThemeOrDefault(
        root_.toStdString(), id.toStdString());
    used_ = QString::fromStdString(loaded.id);
    problem_ = earlierProblem.isEmpty()
                   ? QString::fromStdString(loaded.problem)
                   : earlierProblem;
    scene_.clear();
    depth_.clear();
    values_.clear();
    if (!loaded.id.empty()) {
        const ns::SceneTheme& theme = loaded.theme;
        scene_ = QUrl::fromLocalFile(
            QString::fromStdString(loaded.scenePath.string()));
        depth_ = QUrl::fromLocalFile(
            QString::fromStdString(loaded.depthPath.string()));
        const auto set = [this](const char* name, const QVariant& value) {
            values_.insert(QString::fromLatin1(name), value);
        };
        set("aspect", static_cast<double>(loaded.sceneSize.width) /
                          loaded.sceneSize.height);
        set("eye", QVector2D(static_cast<float>(theme.eyeX),
                             static_cast<float>(theme.eyeY)));
        set("radius", theme.eyeRadius);
        set("glow", colour(theme.glow));
        set("beamColour", colour(theme.beam));
        set("sparkColour", colour(theme.sparks));
        set("fogColour", colour(theme.fog));
        set("fogEyeColour", colour(theme.fogNearEye));
        set("rainColour", colour(theme.rain));
        set("droneColour1", colour(theme.drones[0]));
        set("droneColour2", colour(theme.drones[1]));
        set("lampAxis", lampAxis(theme.glow));
        set("fog", theme.fogAmount);
        set("rain", theme.rainAmount);
        set("beam", theme.beamAmount);
        set("flicker", theme.flickerAmount);
        set("ripple", theme.rippleAmount);
        set("drones", theme.droneCount);
        set("sparks", theme.sparkCount);
    }
    if (!problem_.isEmpty()) {
        qWarning("Nexus scene: theme not used: %s",
                 qUtf8Printable(problem_));
    }
    emit changed();
}

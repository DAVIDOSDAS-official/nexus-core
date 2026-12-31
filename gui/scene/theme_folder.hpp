#pragma once

#include <QObject>
#include <QQmlParserStatus>
#include <QString>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// One theme folder for QML. All reading and checking is done by
// nexus::system (scene_theme.hpp); this only hands over the result.
class ThemeFolder : public QObject, public QQmlParserStatus {
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    QML_ELEMENT

    // Where the theme folders are. Only the tests change it.
    Q_PROPERTY(QString root READ root WRITE setRoot NOTIFY changed)
    // The theme asked for; empty asks for the default one.
    Q_PROPERTY(QString wanted READ wanted WRITE setWanted NOTIFY changed)

    // The theme used, or empty when not even the default one works.
    Q_PROPERTY(QString used READ used NOTIFY changed)
    // Why the one asked for is not used; empty when it is.
    Q_PROPERTY(QString problem READ problem NOTIFY changed)
    Q_PROPERTY(QUrl scene READ scene NOTIFY changed)
    Q_PROPERTY(QUrl depth READ depth NOTIFY changed)
    // Checked numbers and colours, by the names the shader uses.
    Q_PROPERTY(QVariantMap values READ values NOTIFY changed)
    // Every theme that works: a list of
    // { id, name, author, licence }.
    Q_PROPERTY(QVariantList themes READ themes NOTIFY changed)

public:
    explicit ThemeFolder(QObject* parent = nullptr);

    QString root() const { return root_; }
    QString wanted() const { return wanted_; }
    QString used() const { return used_; }
    QString problem() const { return problem_; }
    QUrl scene() const { return scene_; }
    QUrl depth() const { return depth_; }
    QVariantMap values() const { return values_; }
    QVariantList themes() const;

    // Reads once, when QML has set every property; not once for each.
    void classBegin() override {}
    void componentComplete() override;

    void setRoot(const QString& root);
    void setWanted(const QString& wanted);

    // A picture whose first bytes were good and whose rest is not: seen
    // only when Qt decodes it. The default theme takes over.
    Q_INVOKABLE void pictureFailed();

signals:
    void changed();

private:
    void load(const QString& id, const QString& earlierProblem = {});

    bool complete_ = false;
    QString root_;
    QString wanted_;
    QString used_;
    QString problem_;
    QUrl scene_;
    QUrl depth_;
    QVariantMap values_;
};

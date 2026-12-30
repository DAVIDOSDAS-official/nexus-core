#pragma once

#include <QDBusMessage>
#include <QObject>
#include <QtQml/qqmlregistration.h>

// What the wallpaper has to know about the computer before it may move.
class SystemState : public QObject {
    Q_OBJECT
    QML_ELEMENT

    // True only when UPower has said so. Unknown -- no UPower, no answer
    // -- is false, so the wallpaper stays still rather than guessing.
    // Asked directly, not through KDE's battery module: that one is
    // private to Plasma and cannot tell "no battery" from "do not know".
    Q_PROPERTY(bool onMains READ onMains NOTIFY changed)
    // The screen is locked: nobody sees the desktop.
    Q_PROPERTY(bool locked READ locked NOTIFY changed)

public:
    explicit SystemState(QObject* parent = nullptr);

    bool onMains() const { return onMains_; }
    bool locked() const { return locked_; }

signals:
    void changed();

private slots:
    void askPower();
    void lockChanged(bool locked);

private:
    void setMains(bool onMains);

    bool onMains_ = false;
    bool locked_ = false;
};

#include "system_state.hpp"

#include <QDBusConnection>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>

namespace {
const QString kPower = QStringLiteral("org.freedesktop.UPower");
const QString kPowerPath = QStringLiteral("/org/freedesktop/UPower");
const QString kProperties = QStringLiteral("org.freedesktop.DBus.Properties");
const QString kLock = QStringLiteral("org.freedesktop.ScreenSaver");
}  // namespace

SystemState::SystemState(QObject* parent) : QObject(parent) {
    QDBusConnection system = QDBusConnection::systemBus();
    system.connect(kPower, kPowerPath, kProperties,
                   QStringLiteral("PropertiesChanged"), this,
                   SLOT(askPower()));
    auto* watcher = new QDBusServiceWatcher(
        kPower, system, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceRegistered, this,
            &SystemState::askPower);
    connect(watcher, &QDBusServiceWatcher::serviceUnregistered, this,
            [this] { setMains(false); });

    QDBusConnection::sessionBus().connect(
        kLock, QString(), kLock, QStringLiteral("ActiveChanged"), this,
        SLOT(lockChanged(bool)));
    askPower();
}

void SystemState::askPower() {
    QDBusMessage question = QDBusMessage::createMethodCall(
        kPower, kPowerPath, kProperties, QStringLiteral("Get"));
    question << kPower << QStringLiteral("OnBattery");
    auto* answer = new QDBusPendingCallWatcher(
        QDBusConnection::systemBus().asyncCall(question), this);
    connect(answer, &QDBusPendingCallWatcher::finished, this,
            [this](QDBusPendingCallWatcher* call) {
                const QDBusPendingReply<QDBusVariant> reply = *call;
                call->deleteLater();
                const QVariant value =
                    reply.isError() ? QVariant() : reply.value().variant();
                setMains(value.typeId() == QMetaType::Bool &&
                         !value.toBool());
            });
}

void SystemState::lockChanged(bool locked) {
    if (locked != locked_) {
        locked_ = locked;
        emit changed();
    }
}

void SystemState::setMains(bool onMains) {
    if (onMains != onMains_) {
        onMains_ = onMains;
        emit changed();
    }
}

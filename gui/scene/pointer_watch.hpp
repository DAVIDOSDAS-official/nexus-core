#pragma once

#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtQml/qqmlregistration.h>

// Where the mouse is over an item, whatever lies on top of it.
//
// 0.2.45: the eye never followed the mouse in real Plasma. The icon layer
// covers the whole desktop and takes the hover, and Qt then tells neither
// what is under it nor what is around it: a HoverHandler in the
// wallpaper, on its parent and on the window's contentItem all stayed
// silent (tried in Plasma 6.8.4). So this looks at the window's own mouse
// events before they are handed out. It only looks: every event goes on,
// so clicks, icons and menus work as before.
class PointerWatch : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QQuickItem* item READ item WRITE setItem NOTIFY itemChanged)
    // In the item's own coordinates; the last place while not inside.
    Q_PROPERTY(QPointF position READ position NOTIFY changed)
    Q_PROPERTY(bool inside READ inside NOTIFY changed)

public:
    explicit PointerWatch(QObject* parent = nullptr);

    QQuickItem* item() const { return item_; }
    void setItem(QQuickItem* item);
    QPointF position() const { return position_; }
    bool inside() const { return inside_; }

signals:
    void itemChanged();
    void changed();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void watch(QQuickWindow* window);
    void set(QPointF position, bool inside);

    QPointer<QQuickItem> item_;
    QPointer<QQuickWindow> window_;
    QPointF position_;
    bool inside_ = false;
};

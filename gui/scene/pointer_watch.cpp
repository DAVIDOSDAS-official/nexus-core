#include "pointer_watch.hpp"

#include <QEvent>
#include <QSinglePointEvent>

PointerWatch::PointerWatch(QObject* parent) : QObject(parent) {}

void PointerWatch::setItem(QQuickItem* item) {
    if (item == item_) return;
    if (item_) disconnect(item_, nullptr, this, nullptr);
    item_ = item;
    if (item_) connect(item_, &QQuickItem::windowChanged, this, &PointerWatch::watch);
    watch(item_ ? item_->window() : nullptr);
    emit itemChanged();
}

void PointerWatch::watch(QQuickWindow* window) {
    if (window == window_) return;
    if (window_) window_->removeEventFilter(this);
    window_ = window;
    if (window_) window_->installEventFilter(this);
    set(position_, false);
}

bool PointerWatch::eventFilter(QObject* watched, QEvent* event) {
    if (watched == window_ && item_) {
        if (event->type() == QEvent::Leave) {
            set(position_, false);
        } else if (event->type() == QEvent::Enter || event->type() == QEvent::MouseMove) {
            const QPointF place =
                item_->mapFromScene(static_cast<QSinglePointEvent*>(event)->position());
            set(place, item_->contains(place));
        }
    }
    return false;  // never taken: the desktop gets every event
}

void PointerWatch::set(QPointF position, bool inside) {
    if (position == position_ && inside == inside_) return;
    position_ = position;
    inside_ = inside;
    emit changed();
}

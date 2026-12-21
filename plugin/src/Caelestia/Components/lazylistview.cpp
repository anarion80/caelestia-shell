#include "lazylistview.hpp"

#include <algorithm>

namespace caelestia::shell::components {

// --- LazyListViewAttached ---

LazyListViewAttached::LazyListViewAttached(QObject* parent)
    : LazyViewAttached(parent) {}

qreal LazyListViewAttached::visibleHeight() const {
    return m_visibleHeight;
}

void LazyListViewAttached::setVisibleHeight(qreal height) {
    if (qFuzzyCompare(m_visibleHeight + 1.0, height + 1.0))
        return;
    m_visibleHeight = height;
    emit visibleHeightChanged();
}

qreal LazyListViewAttached::visibleWidth() const {
    return m_visibleWidth;
}

void LazyListViewAttached::setVisibleWidth(qreal width) {
    if (qFuzzyCompare(m_visibleWidth + 1.0, width + 1.0))
        return;
    m_visibleWidth = width;
    emit visibleWidthChanged();
}

qreal LazyListViewAttached::layoutY() const {
    return m_layoutY;
}

void LazyListViewAttached::setLayoutY(qreal y) {
    if (qFuzzyCompare(m_layoutY + 1.0, y + 1.0))
        return;
    m_layoutY = y;
    emit layoutYChanged();
}

qreal LazyListViewAttached::layoutX() const {
    return m_layoutX;
}

void LazyListViewAttached::setLayoutX(qreal x) {
    if (qFuzzyCompare(m_layoutX + 1.0, x + 1.0))
        return;
    m_layoutX = x;
    emit layoutXChanged();
}

// --- LazyListView ---

LazyListView::LazyListView(QQuickItem* parent)
    : LazyViewBase(parent) {}

LazyListViewAttached* LazyListView::qmlAttachedProperties(QObject* object) {
    return new LazyListViewAttached(object);
}

LazyListViewAttached* LazyListView::listAttachedFor(QQuickItem* item) {
    return qobject_cast<LazyListViewAttached*>(qmlAttachedPropertiesObject<LazyListView>(item, false));
}

LazyViewAttached* LazyListView::attachedFor(QQuickItem* item) const {
    return listAttachedFor(item);
}

LazyViewAttached* LazyListView::attachedForCreate(QQuickItem* item) const {
    return qobject_cast<LazyListViewAttached*>(qmlAttachedPropertiesObject<LazyListView>(item, true));
}

Qt::Orientation LazyListView::orientation() const {
    return m_orientation;
}

// Switching axis invalidates every measurement, so the content is rebuilt from
// scratch rather than reusing sizes taken along the other axis.
void LazyListView::setOrientation(Qt::Orientation orientation) {
    if (m_orientation == orientation)
        return;
    m_orientation = orientation;
    emit orientationChanged();
    notifyExtentChanged();
    resetContent();
}

bool LazyListView::horizontal() const {
    return m_orientation == Qt::Horizontal;
}

qreal LazyListView::spacing() const {
    return m_spacing;
}

void LazyListView::setSpacing(qreal spacing) {
    if (qFuzzyCompare(m_spacing, spacing))
        return;
    m_spacing = spacing;
    emit spacingChanged();
    polish();
}

// --- Sizing ---

qreal LazyListView::delegateCrossSize() const {
    return horizontal() ? height() : width();
}

qreal LazyListView::visibleSizeOf(QQuickItem* item) const {
    if (!item)
        return 0;

    const auto* attached = listAttachedFor(item);
    if (attached) {
        if (horizontal()) {
            if (attached->visibleWidth() >= 0)
                return attached->visibleWidth();
        } else {
            if (attached->visibleHeight() >= 0)
                return attached->visibleHeight();
        }
    }

    return delegateSize(item);
}

// Size as currently rendered, so scrolling follows in-flight animations
qreal LazyListView::visibleSizeAt(int index) const {
    const auto it = m_delegates.find(index);
    if (it != m_delegates.end() && it->item)
        return visibleSizeOf(it->item);
    return layoutSizeAt(index);
}

// Position in visible-size space; collapsed items add no spacing
qreal LazyListView::visualPosAt(int index) const {
    qreal pos = 0;
    bool hasItem = false;
    for (int i = 0; i < index; ++i) {
        const qreal size = visibleSizeAt(i);
        if (size <= 0)
            continue;
        if (hasItem)
            pos += m_spacing;
        hasItem = true;
        pos += size;
    }
    if (hasItem && visibleSizeAt(index) > 0)
        pos += m_spacing;
    return pos;
}

bool LazyListView::isDelegateReady(QQuickItem* item) {
    if (!item)
        return false;
    const auto* attached = listAttachedFor(item);
    return !attached || attached->ready();
}

// --- Layout ---

void LazyListView::relayout() {
    updateLayoutPositions();
    updateContentSize();
}

// Final positions; collapsed items add no spacing
void LazyListView::updateLayoutPositions() {
    qreal pos = 0;
    bool hasItem = false;
    for (int i = 0; i < static_cast<int>(m_layout.size()); ++i) {
        auto& record = m_layout[i];
        record.target = pos;

        const qreal size = layoutSizeAt(i);
        if (size <= 0)
            continue;

        if (hasItem) {
            pos += m_spacing;
            record.target = pos;
        }
        hasItem = true;
        pos += size;
    }

    setLayoutSize(pos);
}

// Content extent tracks actual visible sizes so scrolling follows animations
void LazyListView::updateContentSize() {
    const int last = static_cast<int>(m_layout.size()) - 1;
    const qreal visEnd = last < 0 ? 0 : visualPosAt(last) + visibleSizeAt(last);
    setContentSize(std::max(visEnd, dyingExtent()));
}

int LazyListView::spanCount() const {
    return static_cast<int>(m_layout.size());
}

qreal LazyListView::spanTop(int span) const {
    return m_layout[span].target;
}

qreal LazyListView::spanHeight(int span) const {
    return layoutSizeAt(span);
}

std::pair<int, int> LazyListView::itemsForSpans(int first, int last) const {
    return { first, last };
}

void LazyListView::viewWidthChanged(qreal newWidth, qreal oldWidth) {
    Q_UNUSED(oldWidth)

    if (horizontal())
        return;

    for (const auto& entry : std::as_const(m_delegates)) {
        if (entry.item)
            entry.item->setWidth(newWidth);
    }
}

void LazyListView::viewHeightChanged(qreal newHeight, qreal oldHeight) {
    Q_UNUSED(oldHeight)

    if (!horizontal())
        return;

    for (const auto& entry : std::as_const(m_delegates)) {
        if (entry.item)
            entry.item->setHeight(newHeight);
    }
}

// --- Delegates ---

void LazyListView::placeCreatedDelegate(DelegateEntry& entry) {
    setDelegateMainPos(entry.item, m_layout[entry.modelIndex].target);
    updateLayoutPos(entry.item, entry.modelIndex);
}

void LazyListView::positionDelegate(DelegateEntry& entry) {
    const int idx = entry.modelIndex;
    if (idx < 0 || idx >= static_cast<int>(m_layout.size()))
        return;

    if (m_layout[idx].sizeKnown && qFuzzyIsNull(m_layout[idx].size))
        return;

    // setDelegateMainPos goes through the property system so Behaviors fire
    setDelegateMainPos(entry.item, m_layout[idx].target);
    updateLayoutPos(entry.item, idx);
}

// Publishes the non-animated position so delegates can read it while they animate
void LazyListView::updateLayoutPos(QQuickItem* item, int index) {
    auto* attached = listAttachedFor(item);
    if (!attached)
        return;

    const qreal value = m_layout[index].target - m_contentPos;
    if (horizontal())
        attached->setLayoutX(value);
    else
        attached->setLayoutY(value);
}

// Size tracking is deferred until the delegate signals ready
void LazyListView::delegateCreated(DelegateEntry& entry) {
    const auto* attached = listAttachedFor(entry.item);
    if (!attached) {
        LazyViewBase::delegateCreated(entry);
        return;
    }

    auto* item = entry.item;
    connect(attached, &LazyListViewAttached::visibleHeightChanged, this, [this] {
        polish();
    });
    connect(attached, &LazyListViewAttached::visibleWidthChanged, this, [this] {
        polish();
    });
    connect(attached, &LazyViewAttached::readyChanged, this, [this, item] {
        onDelegateSizeChanged(item);
    });
}

// Measurements are ignored until the delegate reports itself ready
void LazyListView::onDelegateSizeChanged(QQuickItem* item) {
    if (!isDelegateReady(item))
        return;
    LazyViewBase::onDelegateSizeChanged(item);
}

// Delayed reveals seed the main-axis position from the visual one so the move animates
void LazyListView::revealDelegate(DelegateEntry& entry, bool delayed) {
    const int idx = entry.modelIndex;
    if (delayed && idx >= 0 && idx < static_cast<int>(m_layout.size())) {
        const qreal pos = visualPosAt(idx) - m_contentPos;
        if (horizontal())
            entry.item->setX(pos);
        else
            entry.item->setY(pos);
    }

    LazyViewBase::revealDelegate(entry, delayed);
}

} // namespace caelestia::shell::components

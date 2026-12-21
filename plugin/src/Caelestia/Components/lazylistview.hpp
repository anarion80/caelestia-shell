#pragma once

#include <qqmlintegration.h>
#include <qquickitem.h>

#include "lazyviewbase.hpp"

namespace caelestia::shell::components {

class LazyListViewAttached : public LazyViewAttached {
    Q_OBJECT

    Q_PROPERTY(qreal visibleHeight READ visibleHeight WRITE setVisibleHeight NOTIFY visibleHeightChanged)
    Q_PROPERTY(qreal visibleWidth READ visibleWidth WRITE setVisibleWidth NOTIFY visibleWidthChanged)
    Q_PROPERTY(qreal layoutY READ layoutY NOTIFY layoutYChanged)
    Q_PROPERTY(qreal layoutX READ layoutX NOTIFY layoutXChanged)

public:
    explicit LazyListViewAttached(QObject* parent = nullptr);

    [[nodiscard]] qreal visibleHeight() const;
    void setVisibleHeight(qreal height);

    [[nodiscard]] qreal visibleWidth() const;
    void setVisibleWidth(qreal width);

    [[nodiscard]] qreal layoutY() const;
    void setLayoutY(qreal y);

    [[nodiscard]] qreal layoutX() const;
    void setLayoutX(qreal x);

signals:
    void visibleHeightChanged();
    void visibleWidthChanged();
    void layoutYChanged();
    void layoutXChanged();

private:
    qreal m_visibleHeight = -1;
    qreal m_visibleWidth = -1;
    qreal m_layoutY = 0;
    qreal m_layoutX = 0;
};

// List whose delegates animate themselves: the main-axis position goes through Behaviors,
// visible size is reported back
class LazyListView : public LazyViewBase {
    Q_OBJECT
    QML_ELEMENT
    QML_ATTACHED(LazyListViewAttached)

    Q_PROPERTY(Qt::Orientation orientation READ orientation WRITE setOrientation NOTIFY orientationChanged)
    Q_PROPERTY(qreal spacing READ spacing WRITE setSpacing NOTIFY spacingChanged)

public:
    explicit LazyListView(QQuickItem* parent = nullptr);

    static LazyListViewAttached* qmlAttachedProperties(QObject* object);

    [[nodiscard]] Qt::Orientation orientation() const;
    void setOrientation(Qt::Orientation orientation);

    [[nodiscard]] qreal spacing() const;
    void setSpacing(qreal spacing);

signals:
    void orientationChanged();
    void spacingChanged();

protected:
    [[nodiscard]] bool horizontal() const override;
    void relayout() override;
    [[nodiscard]] int spanCount() const override;
    [[nodiscard]] qreal spanTop(int span) const override;
    [[nodiscard]] qreal spanHeight(int span) const override;
    [[nodiscard]] std::pair<int, int> itemsForSpans(int first, int last) const override;
    [[nodiscard]] qreal delegateCrossSize() const override;
    [[nodiscard]] qreal visibleSizeOf(QQuickItem* item) const override;
    void placeCreatedDelegate(DelegateEntry& entry) override;
    void positionDelegate(DelegateEntry& entry) override;
    void delegateCreated(DelegateEntry& entry) override;
    void onDelegateSizeChanged(QQuickItem* item) override;
    void revealDelegate(DelegateEntry& entry, bool delayed) override;
    void viewWidthChanged(qreal newWidth, qreal oldWidth) override;
    void viewHeightChanged(qreal newHeight, qreal oldHeight) override;
    [[nodiscard]] LazyViewAttached* attachedFor(QQuickItem* item) const override;
    [[nodiscard]] LazyViewAttached* attachedForCreate(QQuickItem* item) const override;

private:
    [[nodiscard]] static LazyListViewAttached* listAttachedFor(QQuickItem* item);
    [[nodiscard]] static bool isDelegateReady(QQuickItem* item);
    [[nodiscard]] qreal visibleSizeAt(int index) const;
    [[nodiscard]] qreal visualPosAt(int index) const;
    void updateLayoutPositions();
    void updateContentSize();
    void updateLayoutPos(QQuickItem* item, int index);

    Qt::Orientation m_orientation = Qt::Vertical;

    qreal m_spacing = 0;
};

} // namespace caelestia::shell::components

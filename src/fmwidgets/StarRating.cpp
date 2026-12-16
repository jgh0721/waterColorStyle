#include "fmwidgets/StarRating.h"

#include <QAccessibleWidget>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStyle>
#include <QStyleOptionFocusRect>
#include <cmath>
#include <QtMath>

namespace fm::ui {
namespace {
class AccessibleRating final : public QAccessibleWidget
{
public:
    explicit AccessibleRating(StarRating *rating) : QAccessibleWidget(rating, QAccessible::Slider) {}
    QString text(QAccessible::Text type) const override
    {
        return type == QAccessible::Value ? widget()->accessibleDescription() : QAccessibleWidget::text(type);
    }
    QAccessible::State state() const override
    {
        auto result = QAccessibleWidget::state();
        result.readOnly = static_cast<StarRating *>(widget())->isReadOnly();
        return result;
    }
};
} // namespace

StarRating::StarRating(QWidget *parent) : QWidget(parent)
{
    static const bool registered = [] {
        QAccessible::installFactory([](const QString &name, QObject *object) -> QAccessibleInterface * {
            if (name == StarRating::staticMetaObject.className())
                return new AccessibleRating(static_cast<StarRating *>(object));
            return nullptr;
        });
        return true;
    }();
    Q_UNUSED(registered)
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setMouseTracking(true);
    setAccessibleName(tr("평점"));
    describe();
}

void StarRating::describe()
{
    setAccessibleDescription(m_mixed ? tr("여러 값") : m_value < 0 ? tr("미지정") : tr("%1 / 5").arg(m_value));
    QAccessibleValueChangeEvent changed(this, accessibleDescription());
    QAccessible::updateAccessibility(&changed);
    update();
}

void StarRating::setValue(int value)
{
    m_mixed = false;
    m_value = qBound(-1, value, 5);
    describe();
}

void StarRating::setReadOnly(bool readOnly)
{
    m_readOnly = readOnly;
    m_hover = 0;
    update();
}

void StarRating::setMixed(bool mixed)
{
    m_mixed = mixed;
    describe();
}

QSize StarRating::sizeHint() const
{
    const int side = fontMetrics().height() + 4;
    return {5 * side, side};
}

void StarRating::Paint(QPainter *painter, const QRect &rect, int value, const QPalette &palette, bool mixed)
{
    const qreal side = qMin(rect.width() / 5.0, qreal(rect.height()));
    if (side <= 2) return;
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    QPainterPath star;
    for (int i = 0; i < 10; ++i) {
        const qreal angle = qDegreesToRadians(180.0) * (i * 0.2 - 0.5);
        const qreal r = (side - 3) * (i % 2 ? 0.235 : 0.5);
        const QPointF point(r * std::cos(angle), r * std::sin(angle));
        if (i == 0) star.moveTo(point);
        else star.lineTo(point);
    }
    star.closeSubpath();
    painter->translate(rect.left() + side / 2, rect.top() + rect.height() / 2.0);
    if (mixed) painter->setOpacity(painter->opacity() * 0.45);
    for (int i = 0; i < 5; ++i) {
        const bool filled = !mixed && value > i;
        const auto color = palette.color(filled ? QPalette::Highlight : QPalette::Text);
        painter->setPen(color);
        painter->setBrush(filled ? QBrush(color) : QBrush(Qt::NoBrush));
        painter->drawPath(star);
        painter->translate(side, 0);
    }
    painter->restore();
}

void StarRating::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    Paint(&painter, rect(), m_hover ? m_hover : m_value, palette(), !m_hover && m_mixed);
    if (hasFocus()) {
        QStyleOptionFocusRect opt;
        opt.initFrom(this);
        style()->drawPrimitive(QStyle::PE_FrameFocusRect, &opt, &painter, this);
    }
}

int StarRating::starAt(const QPoint &point) const
{
    if (!rect().contains(point)) return 0;
    const int index = int(point.x() / qMin(width() / 5.0, qreal(height())));
    return index < 5 ? index + 1 : 0;
}

void StarRating::edit(int value)
{
    if (m_readOnly) return;
    m_hover = 0;
    setValue(value);
    emit valueEdited(m_value);
}

void StarRating::mouseMoveEvent(QMouseEvent *event)
{
    m_hover = m_readOnly ? 0 : starAt(event->position().toPoint());
    update();
}

void StarRating::mousePressEvent(QMouseEvent *event)
{
    const int star = starAt(event->position().toPoint());
    if (star && event->button() == Qt::LeftButton)
        edit(!m_mixed && m_value == star ? 0 : star);
}

void StarRating::leaveEvent(QEvent *)
{
    m_hover = 0;
    update();
}

void StarRating::keyPressEvent(QKeyEvent *event)
{
    const int key = event->key();
    if (event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))
        return QWidget::keyPressEvent(event);
    if (key >= Qt::Key_0 && key <= Qt::Key_5) edit(key - Qt::Key_0);
    else if (key == Qt::Key_Delete || key == Qt::Key_Backspace) edit(-1);
    else if (key == Qt::Key_Left || key == Qt::Key_Down) edit(qMax(0, m_value - 1));
    else if (key == Qt::Key_Right || key == Qt::Key_Up) edit(qMin(5, qMax(0, m_value) + 1));
    else QWidget::keyPressEvent(event);
}

} // namespace fm::ui

#include "fmwidgets/CalloutFrame.h"

#include <fmstyle/ThemeManager.h>
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>

namespace fm::ui {

CalloutFrame::CalloutFrame(QWidget *parent)
    : QFrame(parent, Qt::Popup | Qt::FramelessWindowHint), m_content(new QWidget(this))
{
    setAttribute(Qt::WA_TranslucentBackground);
    auto *box = new QVBoxLayout(this);
    box->addWidget(m_content);
    setArrowSide(Left);
    connect(&fm::style::ThemeManager::instance(), &fm::style::ThemeManager::changed,
            this, [this] { update(); });
}

void CalloutFrame::setArrowSide(ArrowSide side)
{
    m_side = side;
    layout()->setContentsMargins(side == Left ? 10 : 1, 1, side == Right ? 10 : 1, 1);
    update();
}

void CalloutFrame::setArrowOffset(int offset)
{
    m_offset = offset;
    update();
}

void CalloutFrame::paintEvent(QPaintEvent *)
{
    using fm::style::Token;
    const auto &tc = fm::style::themeColorsFor(this);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (m_side == Right) {
        p.translate(width(), 0);
        p.scale(-1, 1);
    }
    QPainterPath body, arrow;
    body.addRoundedRect(QRectF(9.5, .5, width() - 10., height() - 1.), 7., 7.);
    const qreal y = qBound(16, m_offset, qMax(16, height() - 16));
    arrow.moveTo(10., y - 8.);
    arrow.lineTo(1., y);
    arrow.lineTo(10., y + 8.);
    arrow.closeSubpath();
    p.setPen(tc[Token::Line]);
    p.setBrush(tc[Token::Surface]);
    p.drawPath(body.united(arrow));
}

} // namespace fm::ui

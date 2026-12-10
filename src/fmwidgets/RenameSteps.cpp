#include "fmwidgets/RenameSteps.h"

#include <fmstyle/StylePaint.h>
#include <fmstyle/ThemeManager.h>

#include <QEvent>
#include <QPainter>

namespace fm::ui {

namespace fs = fm::style;
using T = fs::Token;

namespace {

constexpr int kStepDiameter = 17;
constexpr int kTokenHeight = 18;
constexpr int kTokenPad = 5;
constexpr int kStripHeight = 22;
constexpr int kStripLeft = 4;
constexpr int kStripRight = 10;
constexpr int kLeadPad = 5;
constexpr int kLeadGap = 7;
constexpr int kBadgeGap = 4;
constexpr int kSeparatorGap = 5;

QFont stepFont(const QFont &base)
{
    return fs::pixelFont(base, 10.5, QFont::DemiBold);
}

QFont tokenFont(const QFont &base)
{
    QFont font = fs::pixelFont(base, 11.5);
    font.setFamilies({QStringLiteral("Cascadia Mono"), QStringLiteral("Consolas"), QStringLiteral("Courier New")});
    font.setStyleHint(QFont::Monospace);
    return font;
}

QString separator()
{
    return QStringLiteral("›");
}

} // namespace

// ---------------------------------------------------------------------------------------------
// RenameBadge

RenameBadge::RenameBadge(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

RenameBadge::RenameBadge(Kind kind, const QString &text, QWidget *parent)
    : RenameBadge(parent)
{
    setBadge(kind, text);
}

RenameBadge::RenameBadge(const QString &token, RenameTone tone, QWidget *parent)
    : RenameBadge(parent)
{
    setBadge(Kind::Token, token, tone);
}

void RenameBadge::setBadge(Kind kind, const QString &text, RenameTone tone)
{
    m_kind = kind;
    m_text = text;
    m_tone = tone;
    setAccessibleName(text);
    updateGeometry();
    update();
}

QSize RenameBadge::badgeSize(Kind kind, const QString &text, const QFont &base)
{
    if (kind != Kind::Token)
        return {kStepDiameter, kStepDiameter};
    return {QFontMetrics(tokenFont(base)).horizontalAdvance(text) + 2 * kTokenPad, kTokenHeight};
}

void RenameBadge::paintBadge(QPainter &painter, const QRect &rect, Kind kind, const QString &text, RenameTone tone,
                             const QFont &base, const QWidget *widget)
{
    const fs::ThemeColors &tc = fs::themeColorsFor(widget);
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QRectF box = QRectF(rect).adjusted(0.5, 0.5, -0.5, -0.5);
    switch (kind) {
    case Kind::Step:
        painter.setPen(Qt::NoPen);
        painter.setBrush(tc[T::Accent]);
        painter.drawEllipse(box);
        painter.setFont(stepFont(base));
        painter.setPen(tc[T::OnAccent]);
        break;
    case Kind::Manual:
        painter.setPen(QPen(tc[T::Fg3], 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(box);
        painter.setFont(stepFont(base));
        painter.setPen(tc[T::Fg2]);
        break;
    case Kind::Token: {
        // 마스크 칸의 토큰은 출처 색 글자다 — 칩은 같은 색 글자에 그 색을 옅게 깐다.
        QColor ink = renameToneColor(tone);
        QColor wash = ink;
        wash.setAlphaF(0.16f);
        painter.setPen(Qt::NoPen);
        painter.setBrush(wash);
        painter.drawRoundedRect(box, 3, 3);
        painter.setFont(tokenFont(base));
        painter.setPen(ink);
        break;
    }
    }
    painter.drawText(rect, Qt::AlignCenter, text);
    painter.restore();
}

QSize RenameBadge::sizeHint() const
{
    return badgeSize(m_kind, m_text, font());
}

void RenameBadge::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    const QSize size = sizeHint();
    const QRect box(QPoint((width() - size.width()) / 2, (height() - size.height()) / 2), size);
    paintBadge(painter, box, m_kind, m_text, m_tone, font(), this);
}

void RenameBadge::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange)
        updateGeometry();
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange)
        update();
}

// ---------------------------------------------------------------------------------------------
// RenameStepStrip

RenameStepStrip::RenameStepStrip(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void RenameStepStrip::setLead(const QString &lead)
{
    m_lead = lead;
    refresh();
}

void RenameStepStrip::setSteps(const QList<Step> &steps)
{
    m_steps = steps;
    refresh();
}

void RenameStepStrip::refresh()
{
    setAccessibleName(text());
    setToolTip(text());
    updateGeometry();
    update();
}

QString RenameStepStrip::text() const
{
    QStringList parts;
    for (const auto &step : m_steps)
        parts.append(step.badge.isEmpty() ? step.text : step.badge + QLatin1Char(' ') + step.text);
    const QString chain = parts.join(QStringLiteral(" ") + separator() + QStringLiteral(" "));
    return m_lead.isEmpty() ? chain : m_lead + QStringLiteral(": ") + chain;
}

QFont RenameStepStrip::textFont() const
{
    return fs::pixelFont(font(), 11.5);
}

QSize RenameStepStrip::sizeHint() const
{
    const QFontMetrics metrics(textFont());
    int width = kStripLeft + kStripRight;
    if (!m_lead.isEmpty())
        width += kLeadPad + metrics.horizontalAdvance(m_lead) + kLeadGap;
    for (int i = 0; i < m_steps.size(); ++i) {
        const auto &step = m_steps.at(i);
        if (!step.badge.isEmpty())
            width += kStepDiameter + kBadgeGap;
        width += metrics.horizontalAdvance(step.text);
        if (i + 1 < m_steps.size())
            width += 2 * kSeparatorGap + metrics.horizontalAdvance(separator());
    }
    return {width, kStripHeight};
}

void RenameStepStrip::paintEvent(QPaintEvent *)
{
    const fs::ThemeColors &tc = fs::themeColorsFor(this);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QRectF pill = QRectF(0, (height() - kStripHeight) / 2.0, width(), kStripHeight).adjusted(0.5, 0.5, -0.5, -0.5);
    painter.setPen(QPen(tc[T::Grid], 1));
    painter.setBrush(tc[T::Alt]);
    painter.drawRoundedRect(pill, pill.height() / 2, pill.height() / 2);

    const QFont font = textFont();
    const QFontMetrics metrics(font);
    painter.setFont(font);
    const int top = int(pill.top());
    const int lineHeight = kStripHeight;
    int x = kStripLeft;
    const auto drawText = [&](const QString &text, const QColor &color) {
        const int advance = metrics.horizontalAdvance(text);
        painter.setPen(color);
        painter.drawText(QRect(x, top, advance + 1, lineHeight), Qt::AlignLeft | Qt::AlignVCenter, text);
        x += advance;
    };
    if (!m_lead.isEmpty()) {
        x += kLeadPad;
        drawText(m_lead, tc[T::Fg3]);
        x += kLeadGap;
    }
    for (int i = 0; i < m_steps.size(); ++i) {
        const auto &step = m_steps.at(i);
        if (!step.badge.isEmpty()) {
            const QRect badge(x, top + (lineHeight - kStepDiameter) / 2, kStepDiameter, kStepDiameter);
            RenameBadge::paintBadge(painter, badge, step.manual ? RenameBadge::Kind::Manual : RenameBadge::Kind::Step,
                                    step.badge, RenameTone::Plain, this->font(), this);
            painter.setFont(font);
            x += kStepDiameter + kBadgeGap;
        }
        drawText(step.text, tc[T::Fg2]);
        if (i + 1 < m_steps.size()) {
            x += kSeparatorGap;
            drawText(separator(), tc[T::Fg3]);
            x += kSeparatorGap;
        }
    }
}

void RenameStepStrip::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange)
        updateGeometry();
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange)
        update();
}

} // namespace fm::ui

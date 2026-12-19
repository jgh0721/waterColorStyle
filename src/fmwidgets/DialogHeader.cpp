#include "fmwidgets/DialogHeader.h"

#include <fmstyle/StylePaint.h>
#include <fmstyle/ThemeManager.h>

#include <QEvent>
#include <QPainter>
#include <QTextLayout>

using namespace Qt::StringLiterals;

namespace fm::ui {

namespace fs = fm::style;
using T = fs::Token;

namespace {

constexpr int kBadge = 40;
constexpr int kTitleLine = 20;
constexpr int kSubtitleLine = 17;     // .sub — 12 px
constexpr int kSubtitleGap = 2;
constexpr int kDescLine = 19;         // .desc — 13 px (여러 줄)
constexpr int kDescGap = 4;

/// 머리 치수 — 종이색은 Carbon 시안 대화상자 골격(SPEC 규칙 5 · 7, hc-carbon-v11.css .dh · .dicon · .ttl · .sub):
/// 아이콘 32(모서리 6) · 간격 16 · 제목 20/28 보통 굵기 · 부제 12/16(여러 줄도 같은 줄 높이) · 제목과 부제 사이 2.
/// 다른 디자인은 예전 목업(.head) 값 그대로.
struct HeaderMetrics
{
    int badge;
    int badgeGap;
    int titlePx;
    QFont::Weight titleWeight;
    int titleLine;
    int subtitlePx;
    int subtitleLine;
    int subtitleGap;
    int descPx;
    int descLine;
    int descGap;
};

HeaderMetrics headerMetrics(const QWidget *w)
{
    if (fs::themeColorsFor(w).isPaperFluent())
        return {32, 16, 20, QFont::Normal, 28, 12, 16, 2, 12, 16, 2};
    return {kBadge, 14, 15, QFont::DemiBold, kTitleLine, 12, kSubtitleLine, kSubtitleGap, 13, kDescLine, kDescGap};
}

fs::Tone toStyleTone(DialogHeader::Tone tone)
{
    switch (tone) {
    case DialogHeader::Info: return fs::Tone::Info;
    case DialogHeader::Danger: return fs::Tone::Danger;
    case DialogHeader::Mute: return fs::Tone::Mute;
    case DialogHeader::Warn: return fs::Tone::Warn;
    case DialogHeader::Ok: return fs::Tone::Ok;
    }
    return fs::Tone::Info;
}

/// 여러 줄 설명(.desc) — 목업 줄높이(designLine: 19, 종이색 16)에 맞춰 줄마다 그 칸의 가운데에 놓는다.
/// painter가 null이면 줄 수만 센다.
int layoutDescription(QPainter *painter, const QString &text, const QFont &font, const QRect &rect, int designLine)
{
    QTextLayout layout(text, font);
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    layout.setTextOption(option);
    layout.beginLayout();
    const int lineHeight = std::max(designLine, QFontMetrics(font).height());
    int lines = 0;
    for (QTextLine line = layout.createLine(); line.isValid(); line = layout.createLine()) {
        line.setLineWidth(std::max(1, rect.width()));
        line.setPosition(QPointF(0, lines * lineHeight + (lineHeight - line.height()) / 2.0));
        ++lines;
    }
    layout.endLayout();
    if (painter)
        layout.draw(painter, rect.topLeft());
    return lines;
}

} // namespace

DialogHeader::DialogHeader(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(&fs::ThemeManager::instance(), &fs::ThemeManager::fontsChanged, this, [this] { updateGeometry(); update(); });
    // 디자인이 바뀌면 치수(아이콘 · 제목 줄)도 바뀐다
    connect(&fs::ThemeManager::instance(), &fs::ThemeManager::changed, this, [this] { updateGeometry(); update(); });
}

void DialogHeader::setTitle(const QString &title)
{
    m_title = title;
    refreshAccessibility();
    update();
}

void DialogHeader::setTitleTo(const QString &titleTo)
{
    m_titleTo = titleTo;
    refreshAccessibility();
    update();
}

void DialogHeader::setSubtitle(const QString &subtitle)
{
    m_subtitle = subtitle;
    refreshAccessibility();
    updateGeometry();
    update();
}

void DialogHeader::setGlyph(glyph::Glyph glyph)
{
    m_glyph = glyph;
    updateGeometry();
    update();
}

void DialogHeader::setTone(Tone tone)
{
    m_tone = tone;
    update();
}

void DialogHeader::setSubtitleElide(Qt::TextElideMode mode)
{
    m_elide = mode;
    update();
}

void DialogHeader::setSubtitleWrap(bool wrap)
{
    if (m_wrap == wrap)
        return;
    m_wrap = wrap;
    QSizePolicy sp = sizePolicy();
    sp.setHeightForWidth(wrap);
    setSizePolicy(sp);
    updateGeometry();
    update();
}

QFont DialogHeader::titleFont() const
{
    const HeaderMetrics m = headerMetrics(this);
    return fs::pixelFont(font(), m.titlePx, m.titleWeight);
}

QFont DialogHeader::subtitleFont() const
{
    const HeaderMetrics m = headerMetrics(this);
    return fs::pixelFont(font(), m_wrap ? m.descPx : m.subtitlePx);
}

int DialogHeader::textLeft() const
{
    if (m_glyph == glyph::None)
        return 0;
    const HeaderMetrics m = headerMetrics(this);
    return m.badge + m.badgeGap;
}

int DialogHeader::heightForWidth(int width) const
{
    const HeaderMetrics m = headerMetrics(this);
    int text = std::max(m.titleLine, QFontMetrics(titleFont()).height());
    if (!m_subtitle.isEmpty()) {
        if (m_wrap) {
            const int w = std::max(1, width - textLeft());
            const int lines = std::max(1, layoutDescription(nullptr, m_subtitle, subtitleFont(), QRect(0, 0, w, 0), m.descLine));
            text += m.descGap + lines * std::max(m.descLine, QFontMetrics(subtitleFont()).height());
        } else {
            text += m.subtitleGap + std::max(m.subtitleLine, QFontMetrics(subtitleFont()).height());
        }
    }
    // 종이색에서 아이콘이 없는 머리(설정 페이지 제목 h2 + 설명)는 글자 높이만큼 — 아이콘 칸 높이를 남기지 않는다
    if (m_glyph == glyph::None && fs::themeColorsFor(this).isPaperFluent())
        return text;
    return std::max(m.badge, text);
}

QSize DialogHeader::sizeHint() const
{
    return QSize(480, heightForWidth(480));
}

QSize DialogHeader::minimumSizeHint() const
{
    return QSize(textLeft() + 120, m_wrap ? heightForWidth(textLeft() + 240) : heightForWidth(0));
}

void DialogHeader::paintEvent(QPaintEvent *)
{
    const fs::ThemeColors &tc = fs::themeColorsFor(this);
    const HeaderMetrics m = headerMetrics(this);
    const bool paper = tc.isPaperFluent();
    QPainter p(this);

    // 배지
    const QRectF badge(0, 0, m.badge, m.badge);
    const fs::Tone tone = toStyleTone(m_tone);
    if (m_glyph != glyph::None) {
        fs::paintBadge(&p, badge, tone, tc);
        const fs::Glyph g = glyph::toStyle(m_glyph);
        // 권한 배지: 방패 24(두 색), 위험 삼각형 22, 나머지 20 (docs/specs/03 §1).
        // 종이색 32 배지는 시안 .dicon 처럼 그림 16 — 방패 · 위험 삼각형만 한 단계 크게(20 · 18)
        const qreal px = paper ? (g == fs::Glyph::Shield ? 20 : (g == fs::Glyph::Warning || g == fs::Glyph::LockKeyhole) ? 18 : 16)
                               : (g == fs::Glyph::Shield ? 24 : (g == fs::Glyph::Warning || g == fs::Glyph::LockKeyhole) ? 22 : 20);
        QRectF ir(0, 0, px, px);
        ir.moveCenter(badge.center());
        if (g == fs::Glyph::Shield)
            fs::paintGlyph(&p, g, ir, tc[T::Shield], tc[T::Shield2]);
        else
            fs::paintGlyph(&p, g, ir, fs::badgeColors(tone, tc).icon);
    }

    // 제목 (+ "→ 대상")
    const int left = textLeft();
    const int width = std::max(0, this->width() - left);
    p.setFont(titleFont());
    p.setPen(tc[T::Fg]);
    const QFontMetrics tfm(p.font());
    // 제목만 있으면 머리 높이의 가운데(아이콘과 같은 가운데 줄), 부제가 있으면 제목 줄 높이
    const int titleHeight = m_subtitle.isEmpty() ? height() : std::max(m.titleLine, tfm.height());
    const QRect titleRect(left, 0, width, titleHeight);
    if (m_titleTo.isEmpty()) {
        p.drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter,
                   tfm.elidedText(m_title, Qt::ElideRight, titleRect.width()));
    } else {
        const int arrow = 14 + 2 * 8;
        const int half = std::max(0, (width - arrow) / 2);
        const QString from = tfm.elidedText(m_title, Qt::ElideMiddle, std::max(half, width - arrow - tfm.horizontalAdvance(m_titleTo)));
        const int fromW = tfm.horizontalAdvance(from);
        p.drawText(QRect(left, 0, fromW, titleHeight), Qt::AlignLeft | Qt::AlignVCenter, from);
        fs::paintGlyph(&p, fs::Glyph::ArrowRight, QRectF(left + fromW + 8, (titleHeight - 14) / 2, 14, 14), tc[T::Fg3]);
        const int toLeft = left + fromW + arrow;
        p.drawText(QRect(toLeft, 0, std::max(0, left + width - toLeft), titleHeight), Qt::AlignLeft | Qt::AlignVCenter,
                   tfm.elidedText(m_titleTo, Qt::ElideMiddle, std::max(0, left + width - toLeft)));
    }

    // 부제
    if (m_subtitle.isEmpty())
        return;
    p.setFont(subtitleFont());
    p.setPen(tc[T::Fg2]);
    if (m_wrap) {
        layoutDescription(&p, m_subtitle, p.font(), QRect(left, titleHeight + m.descGap, width, 0), m.descLine);
        return;
    }
    const QFontMetrics sfm(p.font());
    const QRect r(left, titleHeight + m.subtitleGap, width, std::max(m.subtitleLine, sfm.height()));
    const QString shown = sfm.elidedText(m_subtitle, m_elide, r.width());
    p.drawText(r, Qt::AlignLeft | Qt::AlignVCenter, shown);
    const QString wantedTip = shown != m_subtitle ? m_subtitle : QString();
    if (toolTip() != wantedTip)
        setToolTip(wantedTip);
}

void DialogHeader::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange)
        updateGeometry();
}

void DialogHeader::refreshAccessibility()
{
    setAccessibleName(m_titleTo.isEmpty() ? m_title : m_title + u" → "_s + m_titleTo);
    setAccessibleDescription(m_subtitle);
}

} // namespace fm::ui

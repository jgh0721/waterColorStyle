// 오류 패널 — Carbon 시안 오류 표시 체계(ErrorPanel.h). 치수 · 색은 시안 조각(sian-kit frag er-*.html)과
// kit\bases\errors-system.html 의 ① 알림 · ③ 빈 상태 · ④ 대화상자를 그대로 잰 값이다.

#include "fmwidgets/ErrorPanel.h"

#include "fmwidgets/Button.h"

#include <fmstyle/StylePaint.h>
#include <fmstyle/ThemeColors.h>
#include <fmstyle/ThemeManager.h>

#include <QApplication>
#include <QClipboard>
#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QSvgRenderer>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

namespace fm::ui {

namespace fs = fm::style;
using T = fs::Token;

namespace {

// 시안 조각 치수(px)
constexpr int kPageGap = 16;          // .col.g16
constexpr int kTextGap = 4;           // .col.g4
constexpr int kRowGap = 8;            // .row.g8
constexpr int kPageIcon = 32;
constexpr int kInlineIcon = 20;
constexpr int kInlineIconTop = 4;     // 그림 칸 padding-top 4
constexpr int kInlineBar = 3;         // border-left 3px
constexpr int kTextMax = 600;         // 제목 · 설명 최대 폭
constexpr int kFieldLabel = 128;      // .frow 레이블 열
constexpr int kDetailHead = 32;       // 세부 정보 머리 줄
constexpr qreal kTitlePx = 16;        // 16/22 굵게
constexpr qreal kSmallPx = 12;        // .lbl 12/16

// QSvgRenderer 는 #AARRGGBB 를 읽지 못한다 — 테마 토큰은 불투명이므로 #RRGGBB 로 넘긴다.
QString colorName(const QColor &c)
{
    return c.name(QColor::HexRgb);
}

/// SVG 본문(viewBox) 을 rect 에 그린다. COLOR · DANGER · OK · ACCENT · SURFACE · WARN 자리표시자를 테마 색으로 바꾼다.
void paintSvg(QPainter *p, const QRectF &rect, int viewBox, QString body, const fs::ThemeColors &tc, const QColor &color)
{
    body.replace(u"COLOR"_s, colorName(color));
    body.replace(u"DANGER"_s, colorName(tc[T::Danger]));
    body.replace(u"OK"_s, colorName(tc[T::Ok]));
    body.replace(u"ACCENT"_s, colorName(tc[T::Accent]));
    body.replace(u"SURFACE"_s, colorName(tc[T::Surface]));
    body.replace(u"WARN"_s, colorName(tc[T::Warn]));
    const QString svg = QStringLiteral("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 %1 %1\">%2</svg>").arg(viewBox).arg(body);
    QSvgRenderer renderer(svg.toUtf8());
    renderer.render(p, rect);
}

// 심각도 원(viewBox 20) — 시안 ① 알림 · 비교 창 띠의 그림.
QString severityBody(ErrorPanel::Severity severity)
{
    switch (severity) {
    case ErrorPanel::Warning:
        return u"<path d=\"M10 2l8.5 15h-17z\" fill=\"WARN\"/><path d=\"M10 7.5v5M10 14v1.5\" stroke=\"SURFACE\" stroke-width=\"1.5\"/>"_s;
    case ErrorPanel::Info:
        return u"<circle cx=\"10\" cy=\"10\" r=\"8.5\" fill=\"ACCENT\"/><path d=\"M10 9v5.5M10 5.5v1.5\" stroke=\"SURFACE\" stroke-width=\"1.5\"/>"_s;
    case ErrorPanel::Error:
        break;
    }
    return u"<circle cx=\"10\" cy=\"10\" r=\"8.5\" fill=\"DANGER\"/><path d=\"M7 7l6 6M13 7l-6 6\" stroke=\"SURFACE\" stroke-width=\"1.5\"/>"_s;
}

// 빈 상태 그림(viewBox 32, 선 1.5) — 시안 조각 er-01(폴더 ?) · er-02(자물쇠) · er-03(다시 연결) · er-10(문서 !) · er-12(문서 ?).
QString pageBody(ErrorPanel::Icon icon)
{
    const auto line = u" fill=\"none\" stroke=\"COLOR\" stroke-width=\"1.5\""_s;
    switch (icon) {
    case ErrorPanel::MissingFolder:
        return u"<path d=\"M3.5 8.5v18h25v-15h-13l-3-3z\""_s + line + u" stroke-dasharray=\"3 2\"/>"_s
             + u"<path d=\"M13.5 15.5a2.5 2.5 0 1 1 3.5 2.3c-.7.3-1 .8-1 1.5v.7M16 22.5v1.5\""_s + line + u"/>"_s;
    case ErrorPanel::MissingFile:
        return u"<path d=\"M8 3.5h11l6 6v19H8z M19 3.5v6h6\""_s + line + u" stroke-dasharray=\"3 2\"/>"_s
             + u"<path d=\"M14 15.5a2.5 2.5 0 1 1 3.5 2.3c-.7.3-1 .8-1 1.5v.7M16.5 22.5v1.5\""_s + line + u"/>"_s;
    case ErrorPanel::Locked:
        return u"<rect x=\"7\" y=\"14\" width=\"18\" height=\"13\" rx=\"2\""_s + line + u"/><path d=\"M11 14v-4a5 5 0 0 1 10 0v4\""_s + line + u"/>"_s;
    case ErrorPanel::Reconnect:
        return u"<path d=\"M26 16a10 10 0 1 1-3-7.1M26 5v5h-5\" fill=\"none\" stroke=\"ACCENT\" stroke-width=\"1.5\"/>"_s;
    case ErrorPanel::BrokenFile:
        return u"<path d=\"M8 3.5h11l6 6v19H8z M19 3.5v6h6\""_s + line + u"/>"_s
             + u"<path d=\"M16.5 14v6M16.5 22.5v1.5\" stroke=\"DANGER\" stroke-width=\"1.5\"/>"_s;
    case ErrorPanel::SeverityIcon:
        break;
    }
    return {};
}

/// 패널의 심각도 · 그림 종류를 읽어 그리는 그림 칸. Inline 은 위 4 px 를 띄운 20, Page 는 32.
class IconSlot : public QWidget
{
public:
    explicit IconSlot(ErrorPanel *panel)
        : QWidget(panel), m_panel(panel)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    }
    void sync()
    {
        const bool page = m_panel->placement() == ErrorPanel::Page;
        setFixedSize(page ? QSize(kPageIcon, kPageIcon) : QSize(kInlineIcon, kInlineIcon + kInlineIconTop));
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        const fs::ThemeColors &tc = fs::themeColorsFor(this);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        if (m_panel->placement() == ErrorPanel::Page && m_panel->icon() != ErrorPanel::SeverityIcon) {
            paintSvg(&p, QRectF(0, 0, kPageIcon, kPageIcon), 32, pageBody(m_panel->icon()), tc, tc[T::Fg2]);
            return;
        }
        const int side = m_panel->placement() == ErrorPanel::Page ? kPageIcon : kInlineIcon;
        const int top = m_panel->placement() == ErrorPanel::Page ? 0 : kInlineIconTop;
        paintSvg(&p, QRectF(0, top, side, side), 20, severityBody(m_panel->severity()), tc, tc[T::Fg]);
    }

private:
    ErrorPanel *m_panel;
};

/// 영향 줄의 확인 그림(16, 선 1.5, --ok).
class CheckSlot : public QWidget
{
public:
    explicit CheckSlot(QWidget *parent)
        : QWidget(parent)
    {
        setFixedSize(16, 16);
        setAttribute(Qt::WA_TransparentForMouseEvents);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        const fs::ThemeColors &tc = fs::themeColorsFor(this);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        paintSvg(&p, QRectF(0, 0, 16, 16), 16, u"<path d=\"M3.5 8.5l3 3 6-7\" fill=\"none\" stroke=\"OK\" stroke-width=\"1.5\"/>"_s, tc, tc[T::Ok]);
    }
};

/// 한 줄 말줄임 글(세부 정보 요약 · 레이블 | 값 줄). 줄였을 때 전체를 도구 설명으로 보인다.
class ElideLabel : public QLabel
{
public:
    ElideLabel(Qt::TextElideMode mode, QWidget *parent)
        : QLabel(parent), m_mode(mode)
    {
        setTextFormat(Qt::PlainText);
        // 바라는 폭 = 글 전체(왼쪽 맞춤 줄에서도 보이게), 최소 폭 0(좁으면 말줄임).
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    }
    QSize minimumSizeHint() const override { return {0, fontMetrics().height()}; }
    QSize sizeHint() const override { return {fontMetrics().horizontalAdvance(text()) + 1, fontMetrics().height()}; }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setPen(palette().color(QPalette::WindowText));
        const QString shown = fontMetrics().elidedText(text(), m_mode, contentsRect().width());
        setToolTip(shown == text() ? QString() : text());
        p.drawText(contentsRect(), int(alignment()) | Qt::TextSingleLine, shown);
    }

private:
    Qt::TextElideMode m_mode;
};

/// 펼친 세부 정보 상자: --grid 테두리. Dialog 는 머리 줄(32)을 --alt 로 칠한다.
class DetailBox : public QFrame
{
public:
    explicit DetailBox(ErrorPanel *panel)
        : QFrame(panel), m_panel(panel)
    {
        setObjectName(u"errorDetails"_s);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        const fs::ThemeColors &tc = fs::themeColorsFor(this);
        QPainter p(this);
        const QRect r = rect();
        if (m_panel->placement() == ErrorPanel::Dialog)
            p.fillRect(QRect(r.left(), r.top(), r.width(), kDetailHead), tc[T::Alt]);
        else
            p.fillRect(r, tc[T::Alt]);
        p.setPen(QPen(tc[T::Grid], 1));
        p.setBrush(Qt::NoBrush);
        p.drawRect(r.adjusted(0, 0, -1, -1));
    }

private:
    ErrorPanel *m_panel;
};

QLabel *wrapLabel(QWidget *parent, const QString &name)
{
    auto *label = new QLabel(parent);
    label->setObjectName(name);
    label->setWordWrap(true);
    label->setTextFormat(Qt::PlainText);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return label;
}

/// 보이는 글에만: 경로 구분자(\ /) 뒤에 보이지 않는 줄 바꿈 자리(U+200B)를 넣는다 — 줄 바꿈 레이블은 공백 없는 긴 경로를
/// 끊지 못해 "C:" 뒤에서 통째로 내려간다. 원문(접근성 이름 · 설명, 세부 정보, 복사)에는 넣지 않는다.
QString breakableText(const QString &text)
{
    QString result;
    result.reserve(text.size() + text.size() / 8);
    for (const QChar c : text) {
        result += c;
        if (c == u'\\' || c == u'/')
            result += QChar(0x200B);
    }
    return result;
}

void setTextColor(QWidget *w, const QColor &c)
{
    QPalette pal = w->palette();
    pal.setColor(QPalette::WindowText, c);
    pal.setColor(QPalette::Text, c);
    w->setPalette(pal);
}

} // namespace

ErrorPanel::ErrorPanel(QWidget *parent)
    : ErrorPanel(Page, parent)
{
}

ErrorPanel::ErrorPanel(Placement placement, QWidget *parent)
    : QFrame(parent)
    , m_placement(placement)
{
    m_edges = placement == Dialog ? Qt::Edges() : Qt::Edges(Qt::TopEdge);
    build();
    connect(&fs::ThemeManager::instance(), &fs::ThemeManager::changed, this, [this] {
        applyColors();
        update();
    });
    connect(&fs::ThemeManager::instance(), &fs::ThemeManager::fontsChanged, this, [this] {
        applyFonts();
        relayout();
    });
    relayout();
}

void ErrorPanel::build()
{
    setObjectName(u"errorPanel"_s);
    m_iconSlot = new IconSlot(this);
    m_iconSlot->setObjectName(u"errorIcon"_s);

    m_textBlock = new QWidget(this);
    auto *text = new QVBoxLayout(m_textBlock);
    text->setContentsMargins(0, 0, 0, 0);
    text->setSpacing(kTextGap);
    m_title = wrapLabel(m_textBlock, u"errorTitle"_s);
    m_body = wrapLabel(m_textBlock, u"errorDescription"_s);
    m_hintLabel = wrapLabel(m_textBlock, u"errorHint"_s);
    text->addWidget(m_title);
    text->addWidget(m_body);
    text->addWidget(m_hintLabel);

    m_impactRow = new QWidget(this);
    m_impactRow->setObjectName(u"errorImpactRow"_s);
    auto *impact = new QHBoxLayout(m_impactRow);
    impact->setContentsMargins(0, 0, 0, 0);
    impact->setSpacing(kRowGap);
    m_impactIcon = new CheckSlot(m_impactRow);
    m_impact = wrapLabel(m_impactRow, u"errorImpact"_s);
    impact->addWidget(m_impactIcon, 0, Qt::AlignTop);
    impact->addWidget(m_impact, 1);
    m_impactRow->hide();

    m_fields = new QWidget(this);
    m_fields->setObjectName(u"errorFields"_s);
    m_fieldGrid = new QGridLayout(m_fields);
    m_fieldGrid->setContentsMargins(0, 0, 0, 0);
    m_fieldGrid->setHorizontalSpacing(16);
    m_fieldGrid->setVerticalSpacing(kPageGap);
    m_fieldGrid->setColumnMinimumWidth(0, kFieldLabel);
    m_fieldGrid->setColumnStretch(1, 1);
    m_fields->hide();

    m_actionRow = new QWidget(this);
    m_actionRow->setObjectName(u"errorActions"_s);
    m_actionLayout = new QHBoxLayout(m_actionRow);
    m_actionLayout->setContentsMargins(0, 0, 0, 0);
    m_actionLayout->setSpacing(kRowGap);
    m_actionRow->hide();

    m_detailRow = new QWidget(this);
    m_detailRow->setObjectName(u"errorDetailRow"_s);
    m_detailRowLayout = new QHBoxLayout(m_detailRow);
    m_detailRowLayout->setContentsMargins(0, 0, 0, 0);
    m_detailRowLayout->setSpacing(kRowGap);
    m_toggle = new Button(m_detailRow);
    m_toggle->setObjectName(u"errorDetailsToggle"_s);
    m_toggle->setRole(Button::Link);
    m_toggle->setCheckable(true);
    m_toggle->setAutoDefault(false);
    m_toggle->setFocusPolicy(Qt::StrongFocus);
    m_toggle->setAccessibleName(tr("세부 정보"));
    m_summaryLabel = new ElideLabel(Qt::ElideRight, m_detailRow);
    m_summaryLabel->setObjectName(u"errorSummary"_s);
    m_copy = new Button(tr("복사"), m_detailRow);
    m_copy->setObjectName(u"errorCopy"_s);
    m_copy->setRole(Button::Link);
    m_copy->setAutoDefault(false);
    m_copy->setFocusPolicy(Qt::StrongFocus);
    m_copy->setAccessibleName(tr("세부 정보 복사"));
    m_detailRowLayout->addWidget(m_toggle);
    m_detailRowLayout->addWidget(m_summaryLabel);
    m_detailRowLayout->addWidget(m_copy);
    m_detailRow->hide();
    connect(m_toggle, &QAbstractButton::toggled, this, &ErrorPanel::setDetailsExpanded);
    connect(m_copy, &QAbstractButton::clicked, this, &ErrorPanel::copyDetails);

    m_detailBox = new DetailBox(this);
    m_detailBox->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    m_detailBody = new QLabel(m_detailBox);
    m_detailBody->setObjectName(u"errorDetailText"_s);
    m_detailBody->setTextFormat(Qt::PlainText);
    m_detailBody->setWordWrap(true);
    m_detailBody->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    m_detailBox->hide();

    m_close = new Button(this);
    m_close->setObjectName(u"errorClose"_s);
    m_close->setRole(Button::Subtle);
    m_close->setCompact(true);
    m_close->setGlyph(glyph::Close);
    m_close->setAutoDefault(false);
    m_close->setAccessibleName(tr("알림 닫기"));
    m_close->setToolTip(tr("닫기"));
    m_close->hide();
    connect(m_close, &QAbstractButton::clicked, this, &ErrorPanel::closeRequested);

    applyFonts();
    applyColors();
    refreshTexts();
    refreshDetails();
}

void ErrorPanel::relayout()
{
    // 배치마다 상위 레이아웃을 새로 만든다. 위젯은 그대로 두고(지우지 않는다) 상자만 바꾼다.
    delete layout();
    delete m_detailBox->layout();
    static_cast<IconSlot *>(m_iconSlot)->sync();
    const int top = m_edges.testFlag(Qt::TopEdge) ? 1 : 0;
    const int bottom = m_edges.testFlag(Qt::BottomEdge) ? 1 : 0;
    const bool expanded = m_expanded && !m_detailText.isEmpty();

    // 세부 정보 상자 — Dialog 는 머리 줄(접기 · 요약 · 복사)을 상자 안 위에, 나머지는 펼친 글만.
    auto *box = new QVBoxLayout(m_detailBox);
    box->setSpacing(0);
    if (m_placement == Dialog) {
        box->setContentsMargins(1, 1, 1, 1);
        m_detailRow->setFixedHeight(kDetailHead - 2);  // 위 · 아래 테두리 1 씩
        m_detailRowLayout->setContentsMargins(15, 0, 15, 0);
        m_detailRowLayout->setStretchFactor(m_summaryLabel, 1);
        box->addWidget(m_detailRow);
        // 펼친 글의 여백은 글 칸 자신이 갖는다 — 접혀 숨으면 빈 여백도 남지 않게(머리 줄 32 만).
        m_detailBody->setContentsMargins(15, 8, 15, 8);
        box->addWidget(m_detailBody);
    } else {
        box->setContentsMargins(16, 8, 16, 8);
        m_detailRow->setMinimumHeight(0);
        m_detailRow->setMaximumHeight(QWIDGETSIZE_MAX);
        m_detailRowLayout->setContentsMargins(0, 0, 0, 0);
        m_detailRowLayout->setStretchFactor(m_summaryLabel, 0);
        m_detailBody->setContentsMargins(0, 0, 0, 0);
        box->addWidget(m_detailBody);
    }

    if (m_placement == Page) {
        auto *v = new QVBoxLayout(this);
        v->setContentsMargins(m_pagePadding.left(), m_pagePadding.top() + top, m_pagePadding.right(), m_pagePadding.bottom() + bottom);
        v->setSpacing(kPageGap);
        v->addWidget(m_iconSlot, 0, Qt::AlignLeft);
        v->addWidget(m_textBlock);
        v->addWidget(m_impactRow);
        v->addWidget(m_fields);
        v->addWidget(m_actionRow, 0, Qt::AlignLeft);
        v->addWidget(m_detailRow, 0, Qt::AlignLeft);
        v->addWidget(m_detailBox);
        v->addStretch(1);
    } else if (m_placement == Inline) {
        auto *h = new QHBoxLayout(this);
        h->setContentsMargins(kInlineBar + 16, 8 + top, 8, 8 + bottom);
        h->setSpacing(16);
        h->addWidget(m_iconSlot, 0, Qt::AlignTop);
        auto *column = new QVBoxLayout;
        column->setContentsMargins(0, 4, 0, 4);
        column->setSpacing(kTextGap);
        column->addWidget(m_textBlock);
        column->addWidget(m_impactRow);
        column->addWidget(m_fields);
        auto *row = new QHBoxLayout;
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(kRowGap);
        row->addWidget(m_actionRow);
        row->addWidget(m_detailRow);
        row->addStretch(1);
        if (m_actionsAtEnd) {
            h->addLayout(column, 1);
            column->addWidget(m_detailBox);
            h->addLayout(row);
            h->setAlignment(row, Qt::AlignVCenter);
        } else {
            column->addSpacing(4);  // 단추 줄 margin-top 4
            column->addLayout(row);
            column->addWidget(m_detailBox);
            h->addLayout(column, 1);
        }
        h->addWidget(m_close, 0, Qt::AlignTop);
    } else {
        auto *v = new QVBoxLayout(this);
        v->setContentsMargins(0, top, 0, bottom);
        v->setSpacing(kPageGap);
        v->addWidget(m_textBlock);
        v->addWidget(m_impactRow);
        v->addWidget(m_fields);
        v->addWidget(m_actionRow);
        v->addWidget(m_detailBox);
        v->addStretch(1);
    }

    // 보이기 · 숨기기는 레이아웃을 만든 뒤에 — 상자를 옮기며 부모가 바뀐 위젯(세부 정보 줄)은 숨겨지므로.
    m_title->setVisible(m_placement != Dialog && !m_title->text().isEmpty());
    m_hintLabel->setVisible(m_placement == Dialog && !m_hint.isEmpty());
    m_textBlock->setMaximumWidth(m_placement == Page ? kTextMax : QWIDGETSIZE_MAX);
    m_impactRow->setMaximumWidth(m_placement == Page ? kTextMax : QWIDGETSIZE_MAX);
    m_detailBox->setMaximumWidth(m_placement == Page ? kTextMax : QWIDGETSIZE_MAX);
    m_iconSlot->setVisible(m_placement != Dialog);
    m_actionRow->setVisible(m_placement != Dialog && !m_actions.isEmpty());
    m_close->setVisible(m_placement == Inline && m_closable);
    const bool hasDetails = !m_summary.isEmpty() || !m_detailText.isEmpty();
    m_detailRow->setVisible(hasDetails);
    m_detailBox->setVisible(m_placement == Dialog ? hasDetails : expanded);
    m_detailBody->setVisible(m_placement != Dialog || expanded);
    for (auto *b : std::as_const(m_actions)) {
        // 작은 단추(.btn.xs)는 12/16 글자 · 높이 24.
        b->setFont(m_placement == Inline ? fs::pixelFont(QFont(), kSmallPx) : QFont());
        b->setCompact(m_placement == Inline);
        b->setAutoDefault(m_placement != Dialog);
    }
    // Tab 순서 = 보이는 순서: 행동 단추 → 세부 정보 접기 → 복사 → 닫기.
    QWidget *previous = nullptr;
    const auto chain = [&previous](QWidget *w) {
        if (previous)
            QWidget::setTabOrder(previous, w);
        previous = w;
    };
    for (auto *b : std::as_const(m_actions))
        chain(b);
    chain(m_toggle);
    chain(m_copy);
    chain(m_close);
    refreshDetails();
    updateGeometry();
    update();
}

void ErrorPanel::applyFonts()
{
    const QFont base = font();
    QFont title = m_placement == Page ? fs::pixelFont(QFont(), kTitlePx, QFont::DemiBold) : QFont();
    if (m_placement != Page)
        title.setWeight(QFont::DemiBold);
    m_title->setFont(title);
    m_body->setFont(m_placement == Inline ? fs::pixelFont(QFont(), kSmallPx) : QFont());
    m_hintLabel->setFont(QFont());
    m_impact->setFont(fs::pixelFont(QFont(), kSmallPx));
    m_summaryLabel->setFont(fs::monoFont(kSmallPx));
    m_detailBody->setFont(fs::monoFont(kSmallPx));
    for (auto *label : m_fields->findChildren<QLabel *>())
        label->setFont(QFont());
    Q_UNUSED(base);
}

void ErrorPanel::applyColors()
{
    if (m_applying)
        return;
    m_applying = true;
    const fs::ThemeColors &tc = fs::themeColorsFor(this);
    setTextColor(m_title, tc[T::Fg]);
    setTextColor(m_body, m_placement == Dialog ? tc[T::Fg] : tc[T::Fg2]);
    setTextColor(m_hintLabel, tc[T::Fg2]);
    setTextColor(m_impact, tc[T::Fg2]);
    setTextColor(m_summaryLabel, tc[T::Fg3]);
    setTextColor(m_detailBody, tc[T::Fg2]);
    for (auto *label : m_fields->findChildren<QLabel *>())
        setTextColor(label, label->property("fm.errorFieldLabel").toBool() ? tc[T::Fg2] : tc[T::Fg]);
    m_applying = false;
}

void ErrorPanel::changeEvent(QEvent *event)
{
    QFrame::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange)
        applyColors();
}

void ErrorPanel::paintEvent(QPaintEvent *)
{
    if (m_placement == Dialog)
        return;
    const fs::ThemeColors &tc = fs::themeColorsFor(this);
    QPainter p(this);
    const QRect r = rect();
    p.fillRect(r, m_placement == Page ? tc[T::Surface] : tc[T::Alt]);
    if (m_placement == Inline) {
        const QColor bar = m_severity == Error ? tc[T::Danger] : m_severity == Warning ? tc[T::Warn] : tc[T::Accent];
        p.fillRect(QRect(r.left(), r.top(), kInlineBar, r.height()), bar);
    }
    if (m_edges.testFlag(Qt::TopEdge))
        p.fillRect(QRect(r.left(), r.top(), r.width(), 1), tc[T::Grid]);
    if (m_edges.testFlag(Qt::BottomEdge))
        p.fillRect(QRect(r.left(), r.bottom(), r.width(), 1), tc[T::Grid]);
}

void ErrorPanel::setPlacement(Placement placement)
{
    if (m_placement == placement)
        return;
    m_placement = placement;
    applyFonts();
    applyColors();
    refreshTexts();
    relayout();
}

void ErrorPanel::setSeverity(Severity severity)
{
    m_severity = severity;
    m_iconSlot->update();
    update();
}

void ErrorPanel::setIcon(Icon icon)
{
    m_icon = icon;
    m_iconSlot->update();
}

QString ErrorPanel::title() const
{
    return m_titleText;
}

void ErrorPanel::setTitle(const QString &title)
{
    m_titleText = title;
    m_title->setText(breakableText(title));
    m_title->setVisible(m_placement != Dialog && !title.isEmpty());
    setAccessibleName(title);
}

void ErrorPanel::setDescription(const QString &description)
{
    m_description = description;
    refreshTexts();
}

void ErrorPanel::setHint(const QString &hint)
{
    m_hint = hint;
    refreshTexts();
}

void ErrorPanel::refreshTexts()
{
    // Page · Inline 은 원인과 보충 설명을 한 단락(.sec)으로, Dialog 는 본문 + 보조 두 줄로.
    QString shown;
    if (m_placement == Dialog) {
        shown = m_description;
        m_hintLabel->setText(breakableText(m_hint));
    } else {
        QStringList parts;
        if (!m_description.isEmpty())
            parts << m_description;
        if (!m_hint.isEmpty())
            parts << m_hint;
        shown = parts.join(u' ');
        m_hintLabel->clear();
    }
    m_body->setText(breakableText(shown));
    m_body->setVisible(!shown.isEmpty());
    m_hintLabel->setVisible(m_placement == Dialog && !m_hint.isEmpty());
    setAccessibleDescription(shown);
}

QString ErrorPanel::impact() const
{
    return m_impactText;
}

void ErrorPanel::setImpact(const QString &impact)
{
    m_impactText = impact;
    m_impact->setText(breakableText(impact));
    m_impact->setAccessibleName(impact);
    m_impactRow->setVisible(!impact.isEmpty());
}

void ErrorPanel::addField(const QString &label, const QString &value)
{
    const int row = m_fieldGrid->rowCount();
    auto *caption = new QLabel(label, m_fields);
    caption->setProperty("fm.errorFieldLabel", true);
    caption->setMinimumHeight(32);
    auto *text = new ElideLabel(Qt::ElideMiddle, m_fields);
    text->setText(value);
    text->setMinimumHeight(32);
    m_fieldGrid->addWidget(caption, row, 0);
    m_fieldGrid->addWidget(text, row, 1);
    m_fields->show();
    applyFonts();
    applyColors();
}

void ErrorPanel::clearFields()
{
    while (QLayoutItem *item = m_fieldGrid->takeAt(0)) {
        if (QWidget *w = item->widget())
            w->deleteLater();
        delete item;
    }
    m_fields->hide();
}

Button *ErrorPanel::addAction(const QString &id, const QString &text, ActionRole role)
{
    auto *button = new Button(text, m_actionRow);
    button->setObjectName(u"errorAction."_s + id);
    button->setProperty("fm.errorAction", id);
    button->setRole(role == Primary ? Button::Primary : role == Ghost ? Button::Subtle : Button::Normal);
    button->setCompact(m_placement == Inline);
    button->setAutoDefault(m_placement != Dialog);
    button->setFocusPolicy(Qt::StrongFocus);
    m_actionLayout->addWidget(button);
    m_actions.append(button);
    connect(button, &QAbstractButton::clicked, this, [this, id] { Q_EMIT actionTriggered(id); });
    connect(button, &QObject::destroyed, this, [this, button] { m_actions.removeAll(button); });
    relayout();
    return button;
}

Button *ErrorPanel::action(const QString &id) const
{
    for (auto *b : m_actions)
        if (b->property("fm.errorAction").toString() == id)
            return b;
    return nullptr;
}

void ErrorPanel::clearActions()
{
    const auto list = m_actions;
    m_actions.clear();
    for (auto *b : list) {
        m_actionLayout->removeWidget(b);
        b->hide();
        b->deleteLater();
    }
    relayout();
}

void ErrorPanel::setActionOrder(const QStringList &ids)
{
    QList<Button *> ordered;
    for (const auto &id : ids)
        if (auto *b = action(id); b && !ordered.contains(b))
            ordered.append(b);
    for (auto *b : std::as_const(m_actions))
        if (!ordered.contains(b))
            ordered.append(b);
    if (ordered == m_actions)
        return;
    for (auto *b : std::as_const(ordered))
        m_actionLayout->removeWidget(b);
    for (auto *b : std::as_const(ordered))
        m_actionLayout->addWidget(b);
    m_actions = ordered;
    relayout();
}

bool ErrorPanel::focusPrimaryAction(Qt::FocusReason reason)
{
    Button *target = nullptr;
    for (auto *b : std::as_const(m_actions))
        if (b->role() == Button::Primary && b->isVisibleTo(this) && b->isEnabled()) {
            target = b;
            break;
        }
    if (!target)
        for (auto *b : std::as_const(m_actions))
            if (b->isVisibleTo(this) && b->isEnabled()) {
                target = b;
                break;
            }
    if (!target)
        return false;
    target->setFocus(reason);
    return true;
}

void ErrorPanel::setDetails(const QString &summary, const QString &text)
{
    m_summary = summary;
    m_detailText = text;
    m_summaryLabel->setText(summary);
    m_detailBody->setText(text);
    relayout();
}

void ErrorPanel::setDetailsExpanded(bool expanded)
{
    if (m_expanded == expanded) {
        refreshDetails();
        return;
    }
    m_expanded = expanded;
    relayout();
    Q_EMIT detailsToggled(expanded);
}

void ErrorPanel::refreshDetails()
{
    const bool expanded = m_expanded && !m_detailText.isEmpty();
    {
        const QSignalBlocker blocker(m_toggle);
        m_toggle->setChecked(expanded);
    }
    m_toggle->setText(expanded ? tr("세부 정보 ▾") : tr("세부 정보 ▸"));
    m_toggle->setEnabled(!m_detailText.isEmpty());
    m_toggle->setAccessibleDescription(expanded ? tr("세부 정보를 접습니다") : tr("세부 정보를 펼칩니다"));
    // 복사는 Dialog 머리 줄에서는 늘, 나머지는 펼쳤을 때만(접힌 줄에는 요약 코드만 보인다).
    m_copy->setVisible(!m_detailText.isEmpty() && (m_placement == Dialog || expanded));
    m_summaryLabel->setVisible(!m_summary.isEmpty());
}

void ErrorPanel::copyDetails()
{
    QString text = m_detailText;
    if (!m_summary.isEmpty() && !text.contains(m_summary))
        text = text.isEmpty() ? m_summary : m_summary + u'\n' + text;
    if (text.isEmpty())
        return;
    if (auto *clipboard = QGuiApplication::clipboard())
        clipboard->setText(text);
    Q_EMIT detailsCopied(text);
}

void ErrorPanel::setClosable(bool closable)
{
    m_closable = closable;
    m_close->setVisible(m_placement == Inline && closable);
}

void ErrorPanel::setActionsAtEnd(bool atEnd)
{
    if (m_actionsAtEnd == atEnd)
        return;
    m_actionsAtEnd = atEnd;
    relayout();
}

void ErrorPanel::setEdgeLines(Qt::Edges edges)
{
    if (m_edges == edges)
        return;
    m_edges = edges;
    relayout();
}

void ErrorPanel::setPagePadding(const QMargins &padding)
{
    if (m_pagePadding == padding)
        return;
    m_pagePadding = padding;
    relayout();
}

} // namespace fm::ui

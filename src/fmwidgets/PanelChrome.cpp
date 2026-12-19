// 패널 부품 — 탭 줄 · 드라이브 단추 · 경로 이동 줄 · 상태 줄 (01 §1.3 · 06 §4.12 · §4.14 · §4.15).

#include "fmwidgets/BreadcrumbBar.h"
#include "fmwidgets/DriveButton.h"
#include "fmwidgets/PanelStatusBar.h"
#include "fmwidgets/PanelTabStrip.h"

#include <fmstyle/Glyphs.h>
#include <fmstyle/StylePaint.h>
#include <fmstyle/StyleProps.h>
#include <fmstyle/ThemeManager.h>
#include <fmstyle/WatercolorChrome.h>

#include <QApplication>
#include <QClipboard>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QTextLayout>
#include <QPainterPath>
#include <QShortcut>
#include <QStyleOptionButton>
#include <QStylePainter>
#include <QTabBar>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace fm::ui {

using fm::style::Token;

namespace {

bool isWatercolor(const QWidget *w)
{
    return fm::style::themeColorsFor(w).isWatercolor();
}

/// 시안3 경로 칸 — 둥근 입력 바탕(모서리 6), 활성 패널은 강조 1 px 테두리 + 아래 2 px 강조선.
void paintPaperField(QPainter *p, const QRect &rect, const fm::style::ThemeColors &tc, bool active)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = QRectF(rect).adjusted(0.5, 0.5, -0.5, -0.5);
    p->setPen(QPen(active ? tc[Token::Accent] : tc[Token::BtnLine], 1.0));
    p->setBrush(tc[Token::Field]);
    p->drawRoundedRect(r, 6, 6);
    if (active) {
        QPainterPath clip;
        clip.addRoundedRect(QRectF(rect), 6, 6);
        p->setClipPath(clip);
        p->fillRect(QRectF(rect.left(), rect.bottom() - 1.0, rect.width(), 2.0), tc[Token::Accent]);
    }
    p->restore();
}

/// 전체 경로를 조각으로 — "C:\Users\a" → {"C:", "Users", "a"}, UNC는 \\서버\공유를 한 조각으로.
QStringList pathPieces(const QString &path)
{
    QString normal = path;
    normal.replace(u'/', u'\\');
    QStringList pieces;
    if (normal.startsWith(u"\\\\"_s)) {
        const int server = normal.indexOf(u'\\', 2);
        const int share = server < 0 ? -1 : normal.indexOf(u'\\', server + 1);
        pieces.append(share < 0 ? normal : normal.left(share));
        if (share >= 0)
            normal = normal.mid(share + 1);
        else
            normal.clear();
    }
    for (const QString &piece : normal.split(u'\\', Qt::SkipEmptyParts))
        pieces.append(piece);
    return pieces;
}

QColor mix(const QColor &a, const QColor &b, qreal t)
{
    return QColor::fromRgbF(float(a.redF() + (b.redF() - a.redF()) * t), float(a.greenF() + (b.greenF() - a.greenF()) * t),
                            float(a.blueF() + (b.blueF() - a.blueF()) * t));
}

/// 탭 줄의 탭 막대.
/// - 줄임 표시를 켜도 짧은 이름 탭이 스크롤 단추를 부르지 않게 한다. QTabBar는 최소 폭을 "앞 두 글자 + ..."로
///   재므로 ".oit"처럼 짧은 이름은 최소 폭이 원래 폭보다 넓어지고, 막대 폭을 원래 폭에 맞춘 패널에서는
///   그 차이만큼 넘쳐 스크롤 단추가 나온다.
/// - 탭마다 위치 종류 아이콘(Glyph)을 기억해 탭을 옮겨도 따라가고, 시안3에서만 탭 아이콘으로 보인다.
class PanelTabBar final : public QTabBar
{
public:
    explicit PanelTabBar(QWidget *parent)
        : QTabBar(parent)
    {
        // 다른 연결(탭 순서를 읽는 쪽)보다 먼저 순서를 맞춘다.
        connect(this, &QTabBar::tabMoved, this, [this](int from, int to) {
            if (from >= 0 && from < m_glyphs.size() && to >= 0 && to < m_glyphs.size())
                m_glyphs.move(from, to);
        });
    }

    fm::style::Glyph glyph(int index) const
    {
        return index >= 0 && index < m_glyphs.size() ? m_glyphs.at(index) : fm::style::Glyph::None;
    }

    void setGlyph(int index, fm::style::Glyph glyph)
    {
        // 탭 아이콘을 넣으면 막대를 다시 배치하므로 바뀔 때만
        if (index < 0 || index >= m_glyphs.size() || m_glyphs.at(index) == glyph)
            return;
        m_glyphs[index] = glyph;
        applyGlyph(index);
    }

    /// 디자인이 바뀌면 아이콘을 보이거나 숨긴다(색은 아이콘이 그릴 때 테마에서 읽는다).
    void refreshGlyphs()
    {
        const bool shown = showsGlyphs();
        if (shown == m_glyphsShown)
            return;
        m_glyphsShown = shown;
        for (int i = 0; i < m_glyphs.size(); ++i)
            applyGlyph(i);
    }

    QSize minimumSizeHint() const override
    {
        // 스크롤 단추를 켜면 Qt는 탭과 상관없이 "스크롤 단추 폭 × 2 + 75"(시안3 139 px)를 최소 폭으로 준다.
        // 탭 폭 합이 그보다 짧으면 막대가 남는 폭을 빈 칸으로 품어 새 탭 단추가 탭에서 떨어지므로
        // 최소 폭이 탭 폭 합(sizeHint)을 넘지 않게 한다. 탭이 넘칠 때는 그대로라 스크롤 단추가 나온다.
        const QSize scroll = QTabBar::minimumSizeHint();
        return QSize(std::min(scroll.width(), sizeHint().width()), scroll.height());
    }

protected:
    QSize minimumTabSizeHint(int index) const override
    {
        return QTabBar::minimumTabSizeHint(index).boundedTo(tabSizeHint(index));
    }

    void tabInserted(int index) override
    {
        m_glyphs.insert(std::clamp(index, 0, int(m_glyphs.size())), fm::style::Glyph::None);
        QTabBar::tabInserted(index);
    }

    void tabRemoved(int index) override
    {
        if (index >= 0 && index < m_glyphs.size())
            m_glyphs.removeAt(index);
        QTabBar::tabRemoved(index);
    }

private:
    bool showsGlyphs() const { return fm::style::themeColorsFor(this).isPaperFluent(); }

    void applyGlyph(int index)
    {
        const fm::style::Glyph g = m_glyphs.at(index);
        setTabIcon(index, m_glyphsShown && g != fm::style::Glyph::None ? fm::style::tabGlyphIcon(g, this) : QIcon());
    }

    QList<fm::style::Glyph> m_glyphs;
    bool m_glyphsShown = false;
};

/// 새 탭 단추 — 시안3은 탭과 같은 모양(위 모서리 4, 아래는 탭 줄 밑선까지)으로 마우스 올림 때만 채운다.
class NewTabButton final : public QToolButton
{
public:
    using QToolButton::QToolButton;

protected:
    void paintEvent(QPaintEvent *event) override
    {
        const fm::style::ThemeColors &tc = fm::style::themeColorsFor(this);
        if (!tc.isPaperFluent()) {
            QToolButton::paintEvent(event);
            return;
        }
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const bool enabled = isEnabled();
        const bool hot = enabled && (isDown() || underMouse());
        if (hot) {
            constexpr qreal radius = 4.0;
            const QRectF r(rect());  // 실수 사각형 — right · bottom이 폭 · 높이
            QPainterPath path;
            path.moveTo(r.left(), r.bottom());
            path.lineTo(r.left(), r.top() + radius);
            path.arcTo(QRectF(r.left(), r.top(), 2 * radius, 2 * radius), 180, -90);
            path.lineTo(r.right() - radius, r.top());
            path.arcTo(QRectF(r.right() - 2 * radius, r.top(), 2 * radius, 2 * radius), 90, -90);
            path.lineTo(r.right(), r.bottom());
            path.closeSubpath();
            p.fillPath(path, mix(tc[Token::Win], tc[Token::Fg], isDown() ? 0.14 : 0.10));
        }
        const QRectF glyph((width() - 12) / 2, (height() - 12) / 2, 12, 12);
        fm::style::paintGlyph(&p, fm::style::Glyph::PlusSmall, glyph, hot ? tc[Token::Fg] : tc[Token::Fg3]);
    }
};

} // namespace

// ---------------------------------------------------------------- PanelTabStrip

PanelTabStrip::PanelTabStrip(QWidget *parent)
    : QWidget(parent)
    , m_layout(new QHBoxLayout(this))
    , m_tabs(new PanelTabBar(this))
    , m_add(new NewTabButton(this))
{
    m_tabs->setProperty(fm::style::props::kPanelTabs, true);  // 시안3: 비활성 탭도 채운 탭
    m_tabs->setDocumentMode(true);
    m_tabs->setDrawBase(false);
    m_tabs->setExpanding(false);
    m_tabs->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    m_tabs->setElideMode(Qt::ElideNone);
    m_tabs->setMovable(true);
    m_tabs->setUsesScrollButtons(true);
    m_tabs->setSelectionBehaviorOnRemove(QTabBar::SelectPreviousTab);  // 탭을 닫으면 직전 탭으로
    m_tabs->setFocusPolicy(Qt::NoFocus);
    m_tabs->installEventFilter(this);
    m_add->setToolTip(u"새 탭 (Ctrl+T)"_s);
    m_add->setAccessibleName(u"새 탭"_s);
    m_add->setFocusPolicy(Qt::NoFocus);

    m_layout->setSpacing(2);
    m_layout->addWidget(m_tabs, 0, Qt::AlignBottom);
    m_addBox = new QVBoxLayout;
    m_addBox->setSpacing(0);
    m_addBox->addStretch(1);
    m_addBox->addWidget(m_add);
    m_layout->addLayout(m_addBox);
    m_layout->addStretch(1);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    connect(m_add, &QToolButton::clicked, this, &PanelTabStrip::newTabRequested);
    connect(&fm::style::ThemeManager::instance(), &fm::style::ThemeManager::changed, this, &PanelTabStrip::applyMetrics);
    connect(&fm::style::ThemeManager::instance(), &fm::style::ThemeManager::fontsChanged, this, &PanelTabStrip::applyMetrics);
    applyMetrics();
}

bool PanelTabStrip::isPaneActive() const
{
    return property(fm::style::props::kPaneActive).toBool();
}

void PanelTabStrip::setPaneActive(bool active)
{
    fm::style::setPaneActive(this, active);
    m_tabs->update();
}

void PanelTabStrip::applyMetrics()
{
    const fm::style::ThemeColors &tc = fm::style::themeColorsFor(this);
    const bool wc = tc.isWatercolor();
    const bool paper = tc.isPaperFluent();
    // 시안1: 좌우 8 · 탭과 새 탭 사이 4 · 새 탭 28 × 28 투명 / 시안2: 좌우 4 · 새 탭 21 × 21 입체, 바깥 여백 0 0 2 6
    // 시안3: 좌우 8 · 탭이 오른쪽 틈 2를 품어 줄 간격 2(보이는 간격 4) · 새 탭 28 × 27 탭 모양(비활성 탭 높이)
    m_layout->setContentsMargins(wc ? 4 : 8, 0, wc ? 4 : 8, 0);
    m_layout->setSpacing(wc ? 6 : paper ? 2 : 4);
    m_add->setAutoRaise(!wc);
    m_add->setFixedSize(wc ? QSize(21, 21) : paper ? QSize(28, 27) : QSize(28, 28));
    m_add->setIcon(fm::style::glyphIcon(fm::style::Glyph::PlusSmall, wc ? tc[Token::Fg] : tc[Token::Fg3], 12));
    m_add->setIconSize(QSize(12, 12));
    m_addBox->setContentsMargins(0, 0, 0, wc ? 2 : 0);  // 시안2의 새 탭 단추는 밑선에서 2 px 떨어진다
    static_cast<PanelTabBar *>(m_tabs)->refreshGlyphs();
    setFixedHeight(sizeHint().height());
    updateGeometry();
    update();
}

void PanelTabStrip::setTabGlyph(int index, fm::style::Glyph glyph)
{
    static_cast<PanelTabBar *>(m_tabs)->setGlyph(index, glyph);
}

fm::style::Glyph PanelTabStrip::tabGlyph(int index) const
{
    return static_cast<const PanelTabBar *>(m_tabs)->glyph(index);
}

QSize PanelTabStrip::sizeHint() const
{
    // 종이색 탭 글자는 본문 15 px(시안 main .tab) — 탭 높이(CT_TabBarTab: 32 또는 글자 + 8)와 같은 식으로 줄 높이를 잰다
    if (fm::style::themeColorsFor(this).isPaperFluent())
        return QSize(320, std::max(32, QFontMetrics(fm::style::pixelFont(font(), 15)).height() + 8));
    return QSize(320, std::max(isWatercolor(this) ? 28 : 32, QFontMetrics(fm::style::pixelFont(font(), 12)).height() + 10));
}

QSize PanelTabStrip::minimumSizeHint() const
{
    return QSize(80, sizeHint().height());
}

void PanelTabStrip::paintEvent(QPaintEvent *)
{
    const fm::style::ThemeColors &tc = fm::style::themeColorsFor(this);
    QPainter p(this);
    p.fillRect(rect(), tc[Token::Win]);
    const QColor line = tc.isWatercolor() ? fm::style::watercolorChrome(tc.variant()).tabLine : tc[Token::Line];
    p.fillRect(QRect(0, height() - 1, width(), 1), line);
}

void PanelTabStrip::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::StyleChange || event->type() == QEvent::PaletteChange)
        applyMetrics();
}

bool PanelTabStrip::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_tabs && event->type() == QEvent::MouseButtonRelease) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() == Qt::MiddleButton) {
            const int index = m_tabs->tabAt(mouse->position().toPoint());
            if (index >= 0) {
                Q_EMIT closeTabRequested(index);
                return true;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

// ---------------------------------------------------------------- DriveButton

DriveButton::DriveButton(QWidget *parent)
    : QPushButton(parent)
{
    setText(u"D:"_s);
    setAccessibleName(u"드라이브 선택"_s);
    setFocusPolicy(Qt::TabFocus);
    setAutoDefault(false);
    fm::style::setSmall(this);  // 시안2: 작은 입체 단추
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    const auto refresh = [this] {
        updateGeometry();
        update();
    };
    connect(&fm::style::ThemeManager::instance(), &fm::style::ThemeManager::changed, this, refresh);
    connect(&fm::style::ThemeManager::instance(), &fm::style::ThemeManager::fontsChanged, this, refresh);
}

QFont DriveButton::labelFont() const
{
    return fm::style::pixelFont(font(), 12.5, isWatercolor(this) ? QFont::Normal : QFont::DemiBold);
}

QSize DriveButton::sizeHint() const
{
    // 좌우 8 · 아이콘 16 · 간격 6 · 글자 · 간격 6 · 꺾쇠 10. 종이색은 패널 도구 줄의 xs 단추 24(시안 .ptool .btn.xs)
    const int textWidth = QFontMetrics(labelFont()).horizontalAdvance(text());
    const int least = isWatercolor(this) || fm::style::themeColorsFor(this).isPaperFluent() ? 24 : 26;
    return QSize(8 + 16 + 6 + textWidth + 6 + 10 + 8, std::max(least, QFontMetrics(labelFont()).height() + 6));
}

QSize DriveButton::minimumSizeHint() const
{
    return sizeHint();
}

void DriveButton::paintEvent(QPaintEvent *)
{
    const fm::style::ThemeColors &tc = fm::style::themeColorsFor(this);
    const bool wc = tc.isWatercolor();
    QStylePainter p(this);
    QStyleOptionButton option;
    initStyleOption(&option);
    option.features &= ~QStyleOptionButton::HasMenu;  // 꺾쇠는 직접 그린다
    option.text.clear();
    p.drawControl(QStyle::CE_PushButtonBevel, option);

    const bool hot = wc && (isDown() || underMouse()) && isEnabled();
    const QColor text = !isEnabled() ? tc[Token::Fg3]
                      : hot          ? fm::style::watercolorChrome(tc.variant()).hoverFg
                                     : tc[Token::Fg];
    const int shift = isDown() && wc ? 1 : 0;
    const QRect r = rect().translated(shift, shift);
    const qreal cy = r.center().y() + 0.5;
    fm::style::paintGlyph(&p, fm::style::Glyph::Drive, QRectF(r.left() + 8, cy - 8, 16, 16), hot ? text : tc[Token::Fg2]);
    const QFont font = labelFont();
    p.setFont(font);
    p.setPen(text);
    const int textWidth = QFontMetrics(font).horizontalAdvance(this->text());
    p.drawText(QRect(r.left() + 30, r.top(), textWidth + 1, r.height()), Qt::AlignLeft | Qt::AlignVCenter, this->text());
    fm::style::paintGlyph(&p, fm::style::Glyph::ChevronDown, QRectF(r.left() + 30 + textWidth + 6, cy - 5, 10, 10),
                          hot ? text : tc[Token::Fg3]);
}

// ---------------------------------------------------------------- BreadcrumbBar

BreadcrumbBar::BreadcrumbBar(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setAccessibleName(u"경로"_s);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    const auto refresh = [this] {
        updateGeometry();
        layoutCrumbs();
        update();
    };
    connect(&fm::style::ThemeManager::instance(), &fm::style::ThemeManager::changed, this, refresh);
    connect(&fm::style::ThemeManager::instance(), &fm::style::ThemeManager::fontsChanged, this, refresh);
}

bool BreadcrumbBar::watercolor() const
{
    return isWatercolor(this);
}

void BreadcrumbBar::setSegments(const QStringList &segments)
{
    m_segments = segments;
    m_hover = m_pressed = -2;
    layoutCrumbs();
    update();
}

int BreadcrumbBar::PathPx() const
{
    // 종이색 전체 경로 칸은 시안 .ppath .crumb 12 px(xs 칸 24 안), 조각 모드 · 다른 디자인은 13 px
    return fullPathMode_ && fm::style::themeColorsFor(this).isPaperFluent() ? 12 : 13;
}

QSize BreadcrumbBar::sizeHint() const
{
    if (fullPathMode_ && fm::style::themeColorsFor(this).isPaperFluent())
        return QSize(240, std::max(24, QFontMetrics(fm::style::pixelFont(font(), PathPx())).height() + 8));
    return QSize(240, std::max(watercolor() ? 24 : fm::style::themeColorsFor(this).isPaperFluent() ? 28 : 26,
                               QFontMetrics(fm::style::pixelFont(font(), 13)).height() + 8));
}

QSize BreadcrumbBar::minimumSizeHint() const
{
    return QSize(60, sizeHint().height());
}

void BreadcrumbBar::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    layoutCrumbs();
    if (m_editor)
        m_editor->setGeometry(rect());
}

void BreadcrumbBar::layoutCrumbs()
{
    m_crumbs.clear();
    const bool wc = watercolor();
    // 시안1: 꺾쇠 12 + 조각(좌우 6, 높이 26) / 시안2: 들어간 칸 안쪽 2, 조각 20 · 좌우 4
    const int pad = wc ? 4 : 6;
    const int inset = wc ? 2 : 0;
    const QFont regular = fm::style::pixelFont(font(), 13);
    const int crumbHeight = std::max(wc ? 20 : 26, QFontMetrics(regular).height() + 4);
    QFont bold = regular;
    if (!wc)
        bold.setWeight(QFont::DemiBold);
    const int top = (height() - crumbHeight) / 2;
    const int available = width() - 2 * inset;

    auto crumbWidth = [&](int i) {
        const QFont &f = i == m_segments.size() - 1 ? bold : regular;
        return 12 + QFontMetrics(f).horizontalAdvance(m_segments.at(i)) + 2 * pad;
    };
    int first = 0;
    int total = 0;
    for (int i = 0; i < m_segments.size(); ++i)
        total += crumbWidth(i);
    const int ellipsis = 12 + QFontMetrics(regular).horizontalAdvance(u"…"_s) + 2 * pad;
    while (first < m_segments.size() - 1 && total > available) {
        total -= crumbWidth(first);
        if (first == 0)
            total += ellipsis;
        ++first;
    }
    int x = inset;
    auto place = [&](int index, int textWidth) {
        Crumb c;
        c.index = index;
        c.chevron = QRect(x, (height() - 12) / 2, 12, 12);
        x += 12;
        c.rect = QRect(x, top, textWidth + 2 * pad, crumbHeight);
        x += c.rect.width();
        m_crumbs.append(c);
    };
    if (first > 0)
        place(-1, QFontMetrics(regular).horizontalAdvance(u"…"_s));
    for (int i = first; i < m_segments.size(); ++i) {
        const QFont &f = i == m_segments.size() - 1 ? bold : regular;
        place(i, QFontMetrics(f).horizontalAdvance(m_segments.at(i)));
    }
}

int BreadcrumbBar::crumbAt(const QPoint &pos) const
{
    for (const Crumb &c : m_crumbs) {
        if (c.rect.contains(pos))
            return c.index;
    }
    return -2;
}

void BreadcrumbBar::setTailError(bool on, const QString &description)
{
    setAccessibleDescription(on ? description : QString());
    if (m_tailError == on)
        return;
    m_tailError = on;
    update();
}

void BreadcrumbBar::paintEvent(QPaintEvent *)
{
    const fm::style::ThemeColors &tc = fm::style::themeColorsFor(this);
    const bool wc = tc.isWatercolor();
    QPainter p(this);
    if (wc) {
        // 들어간 칸 — 위 · 왼 --x-fo, 아래 · 오른 --x-fb, 안쪽 위 · 왼 --x-fi, 바탕 --field
        const fm::style::WatercolorChrome &x = fm::style::watercolorChrome(tc.variant());
        const QRect r = rect();
        p.fillRect(r, tc[Token::Field]);
        p.fillRect(QRect(r.left(), r.top(), r.width(), 1), x.fieldOuter);
        p.fillRect(QRect(r.left(), r.top(), 1, r.height()), x.fieldOuter);
        p.fillRect(QRect(r.left(), r.bottom(), r.width(), 1), x.fieldBright);
        p.fillRect(QRect(r.right(), r.top(), 1, r.height()), x.fieldBright);
        p.fillRect(QRect(r.left() + 1, r.top() + 1, r.width() - 2, 1), x.fieldInner);
        p.fillRect(QRect(r.left() + 1, r.top() + 1, 1, r.height() - 2), x.fieldInner);
        p.setClipRect(r.adjusted(2, 2, -2, -2));
    }
    if (fullPathMode_ && tc.isPaperFluent()) {
        // 시안3: 입력 칸 안에 앞 조각(보조 글자) › … › 마지막 조각(굵게)
        paintPaperField(&p, rect(), tc, paneActive_);
        const QRect area = rect().adjusted(10, 1, -10, -1);
        const QStringList pieces = pathPieces(m_fullPath);
        if (pieces.isEmpty())
            return;
        const QFont regular = fm::style::pixelFont(font(), PathPx());
        QFont bold = regular;
        bold.setWeight(QFont::DemiBold);
        const QFontMetrics rm(regular), bm(bold);
        const QString sep = u"  \u203A  "_s;
        const QString last = pieces.last();
        const int lastWidth = std::min(area.width(), bm.horizontalAdvance(last));
        int x = area.left();
        if (pieces.size() > 1) {
            const QString head = pieces.mid(0, pieces.size() - 1).join(sep) + sep;
            const QString shown = rm.elidedText(head, Qt::ElideMiddle, std::max(0, area.width() - lastWidth));
            p.setFont(regular);
            p.setPen(tc[Token::Fg2]);
            p.drawText(QRect(x, area.top(), rm.horizontalAdvance(shown), area.height()), Qt::AlignVCenter, shown);
            x += rm.horizontalAdvance(shown);
        }
        p.setFont(bold);
        p.setPen(m_tailError ? tc[Token::Danger] : tc[Token::Fg]);
        p.drawText(QRect(x, area.top(), std::max(0, area.right() - x), area.height()), Qt::AlignVCenter,
                   bm.elidedText(last, Qt::ElideMiddle, std::max(0, area.right() - x)));
        return;
    }
    if (fullPathMode_) {
        const auto TextRect = rect().adjusted(4, 2, -4, -2);
        if (paneActive_) p.fillRect(TextRect, tc[Token::Accent]);
        p.setPen(paneActive_ ? tc[Token::OnAccent] : m_tailError ? tc[Token::Danger] : tc[Token::Fg]);
        p.setFont(fm::style::pixelFont(font(), 13));
        p.drawText(TextRect, Qt::AlignVCenter, p.fontMetrics().elidedText(m_fullPath, Qt::ElideMiddle, TextRect.width()));
        return;
    }
    const QFont regular = fm::style::pixelFont(font(), 13);
    QFont bold = regular;
    if (!wc)
        bold.setWeight(QFont::DemiBold);
    for (const Crumb &c : std::as_const(m_crumbs)) {
        const bool last = c.index == m_segments.size() - 1;
        const bool hover = c.index == m_hover;
        fm::style::paintGlyph(&p, fm::style::Glyph::ChevronRight, QRectF(c.chevron), tc[Token::Fg3]);
        QColor text = last ? (m_tailError ? tc[Token::Danger] : tc[Token::Fg]) : tc[Token::Fg2];
        if (wc)
            text = last && m_tailError ? tc[Token::Danger] : tc[Token::Fg];
        if (hover) {
            p.setRenderHint(QPainter::Antialiasing, !wc);
            p.setPen(Qt::NoPen);
            if (wc) {
                p.setBrush(tc[Token::Accent]);
                text = QColor(0xFF, 0xFF, 0xFF);
            } else {
                QColor fill = tc[Token::Fg];
                fill.setAlphaF(c.index == m_pressed ? 0.10 : 0.06);
                p.setBrush(fill);
            }
            p.drawRoundedRect(QRectF(c.rect), wc ? 0 : 4, wc ? 0 : 4);
        }
        p.setFont(last ? bold : regular);
        p.setPen(text);
        p.drawText(c.rect, Qt::AlignCenter, c.index < 0 ? u"…"_s : m_segments.at(c.index));
    }
}

void BreadcrumbBar::mouseMoveEvent(QMouseEvent *event)
{
    const int hover = crumbAt(event->position().toPoint());
    if (hover != m_hover) {
        m_hover = hover;
        setCursor(hover > -2 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
}

void BreadcrumbBar::leaveEvent(QEvent *event)
{
    QWidget::leaveEvent(event);
    m_hover = m_pressed = -2;
    update();
}

void BreadcrumbBar::mousePressEvent(QMouseEvent *event)
{
    if (m_middleClickPaste && event->button() == Qt::MiddleButton) {
        const auto path = QApplication::clipboard()->text().trimmed();
        if (!path.isEmpty()) Q_EMIT pathEntered(path);
        event->accept(); return;
    }
    if (m_singleClickEdit && event->button() == Qt::LeftButton
        && (fullPathMode_ || crumbAt(event->position().toPoint()) == -2)) {
        startEditing(); event->accept(); return;
    }
    if (event->button() != Qt::LeftButton)
        return;
    if (fullPathMode_) return;
    m_pressed = crumbAt(event->position().toPoint());
    update();
    if (m_pressed == -1) {
        // "…": 숨겨진 마지막 조각으로
        const int firstShown = m_crumbs.size() > 1 ? m_crumbs.at(1).index : 0;
        Q_EMIT segmentClicked(std::max(0, firstShown - 1));
    } else if (m_pressed >= 0) {
        Q_EMIT segmentClicked(m_pressed);
    }
}

void BreadcrumbBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (fullPathMode_ || crumbAt(event->position().toPoint()) == -2)
        startEditing();
}

void BreadcrumbBar::startEditing()
{
    if (!m_editor) {
        m_editor = new QLineEdit(this);
        fm::style::bindMonoFont(m_editor);
        auto *escape = new QShortcut(QKeySequence(Qt::Key_Escape), m_editor, [this] { m_editor->hide(); });
        escape->setContext(Qt::WidgetShortcut);
        connect(m_editor, &QLineEdit::returnPressed, this, [this] {
            const QString path = m_editor->text();
            m_editor->hide();
            Q_EMIT pathEntered(path);
        });
        connect(m_editor, &QLineEdit::editingFinished, m_editor, &QWidget::hide);
    }
    m_editor->setGeometry(rect());
    m_editor->setText(m_fullPath);
    m_editor->selectAll();
    m_editor->show();
    m_editor->setFocus();
}

// ---------------------------------------------------------------- PanelStatusBar

PanelStatusBar::PanelStatusBar(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    connect(&fm::style::ThemeManager::instance(), &fm::style::ThemeManager::changed, this, qOverload<>(&QWidget::update));
    connect(&fm::style::ThemeManager::instance(), &fm::style::ThemeManager::fontsChanged, this, [this] { updateGeometry(); update(); });
}

void PanelStatusBar::setLeftText(const QString &text)
{
    setLeftTextWithWarnings(text, {});
}

void PanelStatusBar::setLeftTextWithWarnings(const QString &text, const QStringList &warnings)
{
    if (m_left == text && m_warnings == warnings)
        return;
    m_warnings = warnings;
    m_left = text;
    update();
}

void PanelStatusBar::setRightText(const QString &text)
{
    if (m_right == text)
        return;
    m_right = text;
    update();
}

QSize PanelStatusBar::sizeHint() const
{
    // 시안1 26, 시안2 23 + 위 여백 3, 종이색 24(Carbon 시안 .pstat xs)
    const int least = fm::style::themeColorsFor(this).isPaperFluent() ? 24 : 26;
    return QSize(320, std::max(least, QFontMetrics(fm::style::pixelFont(font(), 12)).height() + 6));
}

QSize PanelStatusBar::minimumSizeHint() const
{
    return QSize(80, sizeHint().height());
}

void PanelStatusBar::paintEvent(QPaintEvent *)
{
    const fm::style::ThemeColors &tc = fm::style::themeColorsFor(this);
    QPainter p(this);
    p.fillRect(rect(), tc[Token::Win]);
    const int padX = tc.isPaperFluent() ? 16 : 12;  // 종이색 좌우 16(시안 .pstat)
    QRect text = rect().adjusted(padX, 0, -padX, 0);
    if (tc.isWatercolor()) {
        // 얕게 들어간 칸(위 · 왼 --x-lo, 아래 · 오른 --x-hi), 바깥 여백 위 3 · 좌우 3
        const fm::style::WatercolorChrome &x = fm::style::watercolorChrome(tc.variant());
        const QRect box = rect().adjusted(3, 3, -3, 0);
        p.fillRect(QRect(box.left(), box.top(), box.width(), 1), x.lo);
        p.fillRect(QRect(box.left(), box.top(), 1, box.height()), x.lo);
        p.fillRect(QRect(box.left(), box.bottom(), box.width(), 1), x.hi);
        p.fillRect(QRect(box.right(), box.top(), 1, box.height()), x.hi);
        text = box.adjusted(7, 1, -7, -1);
    } else {
        p.fillRect(QRect(0, 0, width(), 1), tc[Token::Line]);
        text.setTop(1);
    }
    const QFont font = fm::style::withTabularNumbers(fm::style::pixelFont(this->font(), 12));
    p.setFont(font);
    p.setPen(tc.isWatercolor() ? tc[Token::Fg] : tc[Token::Fg2]);
    const QFontMetrics fm(font);
    const int rightWidth = fm.horizontalAdvance(m_right);
    p.drawText(text, Qt::AlignRight | Qt::AlignVCenter, m_right);
    const auto left = text.adjusted(0, 0, -(rightWidth + 16), 0);
    const auto shown = fm.elidedText(m_left, Qt::ElideRight, std::max(0, left.width()));
    if (m_warnings.isEmpty() || shown.isEmpty()) {
        p.drawText(left, Qt::AlignLeft | Qt::AlignVCenter, shown);
        return;
    }
    QTextLayout layout(shown, font, this);
    QList<QTextLayout::FormatRange> ranges;
    for (const auto &warning : m_warnings) {
        const auto start = m_left.indexOf(warning);
        if (start < 0 || start >= shown.size()) continue;
        QTextLayout::FormatRange range;
        range.start = int(start);
        range.length = int(std::min(warning.size(), shown.size() - start));
        range.format.setForeground(tc[Token::Warn]);
        ranges.append(range);
    }
    layout.setFormats(ranges);
    layout.beginLayout();
    auto line = layout.createLine();
    line.setLineWidth(left.width());
    layout.endLayout();
    p.setClipRect(left);
    layout.draw(&p, QPointF(left.x(), left.y() + (left.height() - line.height()) / 2));
}

} // namespace fm::ui

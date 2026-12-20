#include "fmstyle/FmStyle.h"
#include "fmstyle/Glyphs.h"
#include "fmstyle/PaperFluentChrome.h"
#include "fmstyle/StylePaint.h"

#include "fmstyle/StyleProps.h"
#include "fmstyle/ThemeManager.h"

#include "ColorMath_p.h"
#include "StyleCommon_p.h"
#include "StyleShared_p.h"

#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QBoxLayout>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPainterPath>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollBar>
#include <QSlider>
#include <QStyleOption>
#include <QTabBar>
#include <QToolButton>
#include <QTreeView>

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace Qt::StringLiterals;

namespace fm::style {

using T = Token;
using namespace detail;

namespace {

// ---------------------------------------------------------------------------------------------
// 크기 — 목업 CSS 값 (장치 독립 픽셀)

constexpr qreal kRadius = 4.0;           // 버튼 · 입력
constexpr qreal kCardRadius = 6.0;       // 카드 · 메뉴 · 탭
constexpr int kButtonHeight = 32;
constexpr int kButtonHeightSmall = 30;
constexpr int kButtonMinWidth = 88;
constexpr int kButtonPadX = 16;
constexpr int kButtonPadXSmall = 12;
constexpr int kSegmentPadX = 11;
constexpr int kInputHeight = 30;
constexpr int kInputPadX = 10;
constexpr int kComboArrowWidth = 28;
constexpr int kSpinButtonWidth = 20;
// 스핀 단추 칸과 오른쪽 테두리 사이. 칸 가운데(= 화살표)를 콤보 상자 꺾쇠와 같은 세로줄(오른쪽 끝에서 15)에 둔다 —
// 설정 카드처럼 콤보 · 스핀이 아래위로 놓이면 화살표 줄이 맞아야 고르게 보인다(12-19 사용자 지적).
constexpr int kSpinButtonInset = 5;
constexpr int kMenuButtonIndicator = 16;  // 분할 도구 단추의 메뉴 칸
constexpr int kToolDropDown = 14;         // 메뉴 달린 도구 단추(분할 아님)의 꺾쇠 자리
constexpr int kIndicator = 16;
constexpr int kSwitchWidth = 40;
constexpr int kSwitchHeight = 20;
constexpr int kSwitchMargin = 2;         // 포커스 링 자리
constexpr int kSwitchGap = 10;
constexpr int kTabHeight = 28;
constexpr int kTabPadX = 14;
constexpr int kHeaderHeight = 26;
constexpr int kItemMinHeight = 24;
constexpr int kMenuItemHeight = 28;
constexpr int kMenuBarItemHeight = 24;
constexpr int kScrollBarExtent = 12;
constexpr int kProgressThickness = 6;
constexpr int kProgressThin = 4;          // fmSize=thin (진행 창 '현재 파일')
constexpr int kProgressThick = 8;         // fmSize=thick (진행 창 '전체')
// 밀도(fmDensity) — 대화상자는 목업 파일 작업 대화상자, 설정은 설정 창
constexpr int kInputHeightDialog = 32;
constexpr int kButtonHeightSmallDialog = 28;
constexpr int kSegmentHeightDialog = 32;
constexpr int kSegmentPadXDialog = 6;
constexpr int kSegmentHeightSmall = 26;   // fmSize=small
constexpr int kSegmentPadXSmall = 12;
constexpr int kSegmentHeightMini = 20;    // fmSize=mini
constexpr int kSegmentPadXMini = 8;
constexpr int kSegmentHeightCompact = 28; // fmSize=compact — 메인 창 주소 줄(전체 28, 안쪽 26)
constexpr int kSegmentPadXCompact = 10;
constexpr int kHeaderHeightFlat = 28;     // 대화상자 · 설정 표 머리글
constexpr int kLinkHeight = 24;           // fmRole=link
constexpr int kKeyChipGap = 8;            // 글자와 키 칩 사이
// Qt 표준 위젯 — 목업이 없어 Windows 11 컨트롤을 토큰 색으로 옮겼다.
constexpr int kTabClose = 16;             // 탭 닫기 단추
constexpr int kSliderHandle = 20;         // 슬라이더 손잡이 지름
constexpr qreal kSliderTrack = 4.0;       // 슬라이더 홈 두께
constexpr int kTitleBarHeight = 30;       // MDI 창 제목 표시줄
constexpr int kCaptionButtonW = 36;       // 제목 표시줄 단추 폭 (높이는 제목 표시줄)
constexpr int kMdiButton = 22;            // 메뉴 막대의 MDI 단추 묶음 한 칸
// 도크(07 §4.2) — 제목 줄 28(글자 높이 + 위아래 5), 단추 22(= 2 × 6 + Qt가 줄인 아이콘 10), 분할선 5
constexpr int kDockTitleMargin = 5;
constexpr int kDockButtonMargin = 6;
constexpr int kDockButton = 2 * kDockButtonMargin + 10;
constexpr int kDockSeparator = 5;
// 시안3(Paper Fluent) — 캔버스 "Paper Fluent 토큰" 보드의 모서리 · 밀도 표
constexpr qreal kPaperRadius = 6.0;        // 단추 · 입력 · 콤보
constexpr qreal kPaperCardRadius = 8.0;    // 카드 · 메뉴 · 팝업
constexpr qreal kPaperSmallRadius = 4.0;   // 커서 · 탭 위쪽 · 도구 설명
constexpr int kSoftListInset = 10;         // 연한 선택 목록: 지시 막대(2 + 3) 뒤 글자까지 띄움
// Carbon 시안(12-19 결정 1): 종이색 컨트롤 높이 3단 — xs 24 · sm 32 · md 40. 단추 · 입력 · 콤보 · 스핀 · 탭 ·
// 목록 머리글 · 메뉴 항목은 sm 32(SPEC 규칙 4, hc-carbon-v11.css .btn · .fld · .tab · .lh · .mi). 작은 단추(xs)는 그대로.
constexpr int kPaperButtonHeight = 32;
constexpr int kPaperButtonHeightSmall = 24;
constexpr int kPaperButtonHeightSmallDialog = 26;
constexpr int kPaperInputHeight = 32;
constexpr int kPaperInputHeightDialog = 32;
constexpr int kPaperTabHeight = 32;
// 시안3 파일 패널 탭(fmPanelTabs): 비활성 탭은 선택 탭보다 3 px 낮은 채운 탭, 탭 사이 2,
// 위치 종류 아이콘은 왼쪽 12 · 아이콘 16 · 간격 6 뒤에 글자.
constexpr int kPanelTabGap = 2;
constexpr int kPanelTabDrop = 3;
constexpr int kPanelTabIconX = 12;
constexpr int kPanelTabIconGap = 6;
constexpr int kPaperHeaderHeight = 32;     // 일반 목록 · 트리 · 표 머리글(평면 머리글 포함). HC 파일 목록 머리글 40은 HC가 따로 정한다
constexpr int kPaperItemMinHeight = 22;
// 메뉴 막대(시안 .menu): 항목 32 · 좌우 12, 막대 좌우 8 · 위아래 0(막대 = 항목 높이 32). 항목 사이는 기본 0 —
// Editor · Viewer · Compare 메뉴 줄(.row gap 0). HC 메뉴 · 도구 줄(.mrow gap 8)은 막대에 fmMenuBarItemSpacing 을 건다.
constexpr int kPaperMenuBarItemHeight = 32;
constexpr int kPaperMenuBarItemPadX = 12;
constexpr int kPaperMenuBarHMargin = 8;
// 시안 .seg(xs 24 · 조각 좌우 12 · 12 px) — 패널 도구 줄 · 시스템 보기 도구 줄의 작은 세그먼트(fmSize=compact)
constexpr int kPaperSegmentHeightCompact = 24;
constexpr int kPaperSegmentPadXCompact = 12;
constexpr int kPaperMenuItemHeight = 32;   // 메뉴 · 문맥 메뉴 항목(.mi 32)
constexpr qreal kPaperMenuShortcutPx = 12; // 단축키 글자 12/16(.mi .k) — 색은 보조 글자(--th = Fg3) 그대로
constexpr int kPaperProgressThickness = 8;

qreal radiusOf(const ThemeColors &tc) { return tc.isPaperFluent() ? kPaperRadius : kRadius; }
qreal cardRadiusOf(const ThemeColors &tc) { return tc.isPaperFluent() ? kPaperCardRadius : kCardRadius; }

// 메뉴 항목의 체크 · 아이콘 열과 글자 자리(항목 왼쪽 기준).
// 시안3에서 아이콘이 있는 메뉴(maxIconWidth > 0)는 시안 12차 메뉴(.mi: 안쪽 여백 16 · 아이콘 칸 16 · 간격 8)처럼
// 판 안쪽에서 아이콘 x16 · 글자 x40. 항목은 판 테두리 안쪽에서 메뉴 가로 여백(PM_MenuHMargin)만큼 들어가 시작하므로
// 그만큼 뺀다. 아이콘이 없는 메뉴와 다른 디자인은 예전 자리(왼쪽 6 + 열 20 + 간격 8)를 그대로 쓴다.
constexpr int kPaperMenuIconX = 16;
constexpr int kPaperMenuIconGap = 8;
constexpr int kPaperMenuTextX = kPaperMenuIconX + 16 + kPaperMenuIconGap;

struct MenuColumns
{
    int iconLeft;
    int iconWidth;
    int textLeft;
    bool slot;  // 시안 12차 아이콘 칸
};

MenuColumns menuColumns(const QStyle *style, const QStyleOptionMenuItem *mi, const QWidget *w, const ThemeColors &tc)
{
    if (tc.isPaperFluent() && mi->maxIconWidth > 0) {
        const int margin = style->pixelMetric(QStyle::PM_MenuHMargin, mi, w);
        return {kPaperMenuIconX - margin, 16, kPaperMenuTextX - margin, true};
    }
    return {6, 20, 6 + 20 - 1 + 8, false};
}

int inputHeight(const QWidget *w, bool paper)
{
    if (paper)
        return density(w) == Density::Dialog ? kPaperInputHeightDialog : kPaperInputHeight;
    return density(w) == Density::Dialog ? kInputHeightDialog : kInputHeight;
}

int progressThickness(const QWidget *w, bool paper)
{
    switch (sizeVariant(w)) {
    case SizeVariant::Thin: return kProgressThin;
    case SizeVariant::Thick: return kProgressThick;
    case SizeVariant::Normal:
    case SizeVariant::Small:
    case SizeVariant::Mini:
    case SizeVariant::Compact: break;
    }
    return paper ? kPaperProgressThickness : kProgressThickness;
}

int segmentHeight(const QWidget *w, bool paper)
{
    switch (sizeVariant(w)) {
    case SizeVariant::Mini: return kSegmentHeightMini;
    case SizeVariant::Small: return kSegmentHeightSmall;
    case SizeVariant::Compact: return paper ? kPaperSegmentHeightCompact : kSegmentHeightCompact;
    case SizeVariant::Normal:
    case SizeVariant::Thin:
    case SizeVariant::Thick: break;
    }
    return density(w) == Density::Dialog ? kSegmentHeightDialog : kButtonHeightSmall;
}

int segmentPadX(const QWidget *w, bool paper)
{
    switch (sizeVariant(w)) {
    case SizeVariant::Mini: return kSegmentPadXMini;
    case SizeVariant::Small: return kSegmentPadXSmall;
    case SizeVariant::Compact: return paper ? kPaperSegmentPadXCompact : kSegmentPadXCompact;
    case SizeVariant::Normal:
    case SizeVariant::Thin:
    case SizeVariant::Thick: break;
    }
    return density(w) == Density::Dialog ? kSegmentPadXDialog : kSegmentPadX;
}

// ---------------------------------------------------------------------------------------------
// 그리기 도우미

void fillRounded(QPainter *p, const QRectF &r, qreal radius, const QBrush &brush)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    p->setPen(Qt::NoPen);
    p->setBrush(brush);
    p->drawRoundedRect(r, radius, radius);
    p->restore();
}

void strokeRounded(QPainter *p, const QRectF &r, qreal radius, const QColor &color,
                   qreal width = 1.0)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    p->setPen(QPen(color, width));
    p->setBrush(Qt::NoBrush);
    p->drawRoundedRect(r, radius, radius);
    p->restore();
}

QColor overlay(const QColor &ink, qreal alpha) { return withAlpha(ink, alpha); }

void drawChevron(QPainter *p, const QPointF &c, qreal s, Qt::ArrowType dir, const QColor &color,
                 qreal width = 1.3)
{
    QPolygonF poly;
    switch (dir) {
    case Qt::DownArrow:
        poly << QPointF(c.x() - s, c.y() - s / 2) << QPointF(c.x(), c.y() + s / 2)
             << QPointF(c.x() + s, c.y() - s / 2);
        break;
    case Qt::UpArrow:
        poly << QPointF(c.x() - s, c.y() + s / 2) << QPointF(c.x(), c.y() - s / 2)
             << QPointF(c.x() + s, c.y() + s / 2);
        break;
    case Qt::RightArrow:
        poly << QPointF(c.x() - s / 2, c.y() - s) << QPointF(c.x() + s / 2, c.y())
             << QPointF(c.x() - s / 2, c.y() + s);
        break;
    case Qt::LeftArrow:
        poly << QPointF(c.x() + s / 2, c.y() - s) << QPointF(c.x() - s / 2, c.y())
             << QPointF(c.x() + s / 2, c.y() + s);
        break;
    default:
        return;
    }
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, width);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    p->setPen(pen);
    p->setBrush(Qt::NoBrush);
    p->drawPolyline(poly);
    p->restore();
}

void drawCheckMark(QPainter *p, const QRectF &box, const QColor &color, qreal width = 1.6)
{
    QPainterPath path;
    path.moveTo(box.left() + box.width() * 0.24, box.top() + box.height() * 0.52);
    path.lineTo(box.left() + box.width() * 0.43, box.top() + box.height() * 0.70);
    path.lineTo(box.left() + box.width() * 0.77, box.top() + box.height() * 0.32);
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, width);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    p->setPen(pen);
    p->setBrush(Qt::NoBrush);
    p->drawPath(path);
    p->restore();
}

// 왼쪽 · 오른쪽 모서리 반지름을 따로 주는 사각형 (세그먼트용).
QPainterPath sidesPath(const QRectF &r, qreal rl, qreal rr)
{
    QPainterPath path;
    path.moveTo(r.left() + rl, r.top());
    path.lineTo(r.right() - rr, r.top());
    if (rr > 0)
        path.arcTo(QRectF(r.right() - 2 * rr, r.top(), 2 * rr, 2 * rr), 90, -90);
    path.lineTo(r.right(), r.bottom() - rr);
    if (rr > 0)
        path.arcTo(QRectF(r.right() - 2 * rr, r.bottom() - 2 * rr, 2 * rr, 2 * rr), 0, -90);
    path.lineTo(r.left() + rl, r.bottom());
    if (rl > 0)
        path.arcTo(QRectF(r.left(), r.bottom() - 2 * rl, 2 * rl, 2 * rl), 270, -90);
    path.lineTo(r.left(), r.top() + rl);
    if (rl > 0)
        path.arcTo(QRectF(r.left(), r.top(), 2 * rl, 2 * rl), 180, -90);
    path.closeSubpath();
    return path;
}

// 위쪽만 둥근 사각형 (탭용).
QPainterPath topRoundedPath(const QRectF &r, qreal radius)
{
    QPainterPath path;
    path.moveTo(r.left(), r.bottom());
    path.lineTo(r.left(), r.top() + radius);
    path.arcTo(QRectF(r.left(), r.top(), 2 * radius, 2 * radius), 180, -90);
    path.lineTo(r.right() - radius, r.top());
    path.arcTo(QRectF(r.right() - 2 * radius, r.top(), 2 * radius, 2 * radius), 90, -90);
    path.lineTo(r.right(), r.bottom());
    path.closeSubpath();
    return path;
}

QColor buttonTextColor(QStyle::State s, ButtonRole role, bool segment, const ThemeColors &tc)
{
    if (!(s & QStyle::State_Enabled))
        return tc[T::Fg3];
    if (segment)
        return (s & QStyle::State_On) ? tc[T::AccentFg] : tc[T::Fg2];
    switch (role) {
    case ButtonRole::Primary: return tc[T::OnAccent];
    case ButtonRole::Danger: return tc[T::OnDanger];
    default: return (s & QStyle::State_On) ? tc[T::AccentFg] : tc[T::Fg];
    }
}

// 입력 상자 바탕: 필드 색 + 버튼 테두리, 아래 선은 메타 글자색(포커스면 강조색 2 px) — Windows 11 방식.
// 오류(fmInvalid)면 테두리와 아래 선이 위험색.
/// 입력 칸 바탕 · 테두리. 읽기 전용(State_ReadOnly)은 창 쪽으로 흐린 바탕에 아래 1 px 선이 없다 —
/// 고칠 수 있는 칸만 밑줄이 있다(포커스 · 오류 2 px 선은 그대로).
void drawInputFrame(QPainter *p, const QRect &rect, QStyle::State s, const ThemeColors &tc, bool invalid = false)
{
    const bool enabled = s & QStyle::State_Enabled;
    const bool focus = s & QStyle::State_HasFocus;
    const bool hover = s & QStyle::State_MouseOver;
    const bool readOnly = s & QStyle::State_ReadOnly;
    const QRectF r = crisp(rect);

    QColor bg = !enabled ? tc[T::Win] : readOnly ? mix(tc[T::Field], tc[T::Win], 0.6) : tc[T::Field];
    if (enabled && hover && !focus && !readOnly)
        bg = mix(bg, tc[T::Fg], 0.025);
    fillRounded(p, r, radiusOf(tc), bg);
    const QColor border = !enabled ? mix(tc[T::BtnLine], tc[T::Win], 0.5) : invalid ? tc[T::Danger] : tc[T::BtnLine];
    strokeRounded(p, r, radiusOf(tc), border);

    if (!enabled)
        return;
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    QPainterPath clip;
    clip.addRoundedRect(QRectF(rect), radiusOf(tc), radiusOf(tc));
    p->setClipPath(clip);
    if (focus || invalid)
        p->fillRect(QRectF(rect.left(), rect.bottom() - 1.0, rect.width(), 2.0), invalid ? tc[T::Danger] : tc[T::Accent]);
    else if (!readOnly)
        p->fillRect(QRectF(rect.left(), rect.bottom(), rect.width(), 1.0), tc[T::Fg3]);
    p->restore();
}

/// 틀 없는 콤보 · 스핀 상자: 바탕 · 테두리 없이 마우스 올림 · 펼침만 옅은 겹침, 포커스는 아래 2 px 강조선.
void drawFramelessInput(QPainter *p, const QRect &rect, QStyle::State s, const ThemeColors &tc)
{
    if (!(s & QStyle::State_Enabled))
        return;
    if (s & (QStyle::State_MouseOver | QStyle::State_On))
        fillRounded(p, crisp(rect), radiusOf(tc), overlay(tc[T::Fg], (s & QStyle::State_On) ? 0.08 : 0.05));
    if (s & QStyle::State_HasFocus)
        p->fillRect(QRectF(rect.left() + 2, rect.bottom() - 1.0, rect.width() - 4, 2.0), tc[T::Accent]);
}

/// 스핀 상자 ± 기호(QAbstractSpinBox::PlusMinus) — 꺾쇠와 같은 크기 · 굵기.
void drawPlusMinus(QPainter *p, const QPointF &c, qreal half, bool plus, const QColor &color)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    p->setPen(QPen(color, 1.2, Qt::SolidLine, Qt::RoundCap));
    p->drawLine(QPointF(c.x() - half, c.y()), QPointF(c.x() + half, c.y()));
    if (plus)
        p->drawLine(QPointF(c.x(), c.y() - half), QPointF(c.x(), c.y() + half));
    p->restore();
}

void drawCheckIndicator(QPainter *p, const QRect &rect, QStyle::State s, const ThemeColors &tc)
{
    const bool enabled = s & QStyle::State_Enabled;
    const bool hover = s & QStyle::State_MouseOver;
    const bool pressed = s & QStyle::State_Sunken;
    const bool on = s & QStyle::State_On;
    const bool partial = s & QStyle::State_NoChange;

    QRectF box(0, 0, kIndicator - 1, kIndicator - 1);
    box.moveCenter(QRectF(rect).center());

    if (on || partial) {
        QColor fill = enabled ? tc[T::Accent] : tc[T::Fg3];
        if (enabled && pressed)
            fill = mix(fill, tc[T::Fg], 0.15);
        else if (enabled && hover)
            fill = mix(fill, tc[T::Fg], 0.08);
        fillRounded(p, box, 3.0, fill);
        const QColor mark = enabled ? tc[T::OnAccent] : tc[T::Win];
        if (partial) {
            p->fillRect(QRectF(box.left() + 3.5, box.center().y() - 0.75, box.width() - 7, 1.5), mark);
        } else {
            drawCheckMark(p, box, mark);
        }
        return;
    }
    QColor fill = enabled ? tc[T::Field] : tc[T::Win];
    if (enabled && pressed)
        fill = mix(fill, tc[T::Fg], 0.10);
    else if (enabled && hover)
        fill = mix(fill, tc[T::Fg], 0.05);
    fillRounded(p, box, 3.0, fill);
    strokeRounded(p, box, 3.0, !enabled ? tc[T::BtnLine] : hover ? tc[T::Fg2] : tc[T::Fg3]);
}

void drawRadioIndicator(QPainter *p, const QRect &rect, QStyle::State s, const ThemeColors &tc)
{
    const bool enabled = s & QStyle::State_Enabled;
    const bool hover = s & QStyle::State_MouseOver;
    const bool pressed = s & QStyle::State_Sunken;
    const bool on = s & QStyle::State_On;

    QRectF box(0, 0, kIndicator - 1, kIndicator - 1);
    box.moveCenter(QRectF(rect).center());
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    if (on) {
        QColor fill = enabled ? tc[T::Accent] : tc[T::Fg3];
        if (enabled && pressed)
            fill = mix(fill, tc[T::Fg], 0.15);
        else if (enabled && hover)
            fill = mix(fill, tc[T::Fg], 0.08);
        p->setPen(Qt::NoPen);
        p->setBrush(fill);
        p->drawEllipse(box);
        const qreal dot = pressed ? 2.5 : hover ? 3.5 : 3.0;
        p->setBrush(enabled ? tc[T::OnAccent] : tc[T::Win]);
        p->drawEllipse(box.center(), dot, dot);
    } else {
        QColor fill = enabled ? tc[T::Field] : tc[T::Win];
        if (enabled && pressed)
            fill = mix(fill, tc[T::Fg], 0.10);
        else if (enabled && hover)
            fill = mix(fill, tc[T::Fg], 0.05);
        p->setPen(QPen(!enabled ? tc[T::BtnLine] : hover ? tc[T::Fg2] : tc[T::Fg3], 1.0));
        p->setBrush(fill);
        p->drawEllipse(box);
    }
    p->restore();
}

// 스위치 — 목업 .swt: 40 × 20, 손잡이 12 px, 가장자리에서 3 px.
void drawSwitch(QPainter *p, const QRect &rect, QStyle::State s, const ThemeColors &tc)
{
    const bool enabled = s & QStyle::State_Enabled;
    const bool hover = s & QStyle::State_MouseOver;
    const bool pressed = s & QStyle::State_Sunken;
    const bool on = s & QStyle::State_On;

    QRectF track(0, 0, kSwitchWidth - 1, kSwitchHeight - 1);
    track.moveCenter(QRectF(rect).center());
    const qreal radius = track.height() / 2.0;

    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    if (!enabled)
        p->setOpacity(0.45);
    if (on) {
        QColor fill = tc[T::Accent];
        if (pressed)
            fill = mix(fill, tc[T::Fg], 0.15);
        else if (hover)
            fill = mix(fill, tc[T::Fg], 0.08);
        p->setPen(Qt::NoPen);
        p->setBrush(fill);
        p->drawRoundedRect(track, radius, radius);
        p->setBrush(tc[T::OnAccent]);
        const qreal knob = hover && !pressed ? 7.0 : 6.0;
        p->drawEllipse(QPointF(track.right() - 9.5, track.center().y()), knob, knob);
    } else {
        QColor fill = tc[T::Field];
        if (pressed)
            fill = mix(fill, tc[T::Fg], 0.10);
        else if (hover)
            fill = mix(fill, tc[T::Fg], 0.05);
        p->setPen(QPen(hover ? tc[T::Fg2] : tc[T::Fg3], 1.0));
        p->setBrush(fill);
        p->drawRoundedRect(track, radius, radius);
        p->setPen(Qt::NoPen);
        p->setBrush(tc[T::Fg2]);
        const qreal knob = hover && !pressed ? 7.0 : 6.0;
        p->drawEllipse(QPointF(track.left() + 9.5, track.center().y()), knob, knob);
    }
    p->restore();
}

/// 시안3 단추: 1 px 테두리 + 안쪽 그림자 선. 보통 단추는 입력칸과 같은 틀의 단색(창 + 글자색 4 %),
/// 기본 · 위험은 채움 워시. 누름은 그림자 없이 납작하게(보통 단추는 입력칸 바탕), 켠 토글은 연한 강조 바탕.
void drawPaperButton(QPainter *p, const QRectF &rect, QStyle::State s, ButtonRole role, const ThemeColors &tc)
{
    const PaperFluentChrome x = paperFluentChrome(tc);
    const bool enabled = s & QStyle::State_Enabled;
    const bool hover = s & QStyle::State_MouseOver;
    const bool pressed = s & QStyle::State_Sunken;
    const bool on = s & QStyle::State_On;
    // 보통 단추(A′): 밝은 워시가 입력칸 옆에서 튀어나와 보이므로 창 바탕에서 4 %만 띄운 단색으로 —
    // 마우스 올림 8 % + 테두리 --fg3, 누름은 입력칸 바탕. 그림자는 기본 단추와 같이 남겨 누를 수 있게 보인다.
    const bool quiet = enabled && !on && role != ButtonRole::Primary && role != ButtonRole::Danger;
    QColor top = quiet ? mix(tc[T::Win], tc[T::Fg], 0.04) : x.buttonHi;
    QColor bottom = quiet ? top : x.buttonLo;
    QColor border = tc[T::BtnLine];
    qreal hoverAmount = 0.04;
    qreal pressAmount = 0.09;
    if (enabled && role == ButtonRole::Primary) {
        top = x.primaryHi;
        bottom = tc[T::Accent];
        border = x.primaryLine;
        hoverAmount = 0.10;
        pressAmount = 0.18;
    } else if (enabled && role == ButtonRole::Danger) {
        top = x.dangerHi;
        bottom = tc[T::DangerFill];
        border = x.dangerLine;
        hoverAmount = 0.10;
        pressAmount = 0.18;
    } else if (on) {
        top = bottom = enabled ? tc[T::AccentSoft] : mix(tc[T::AccentSoft], tc[T::Win], 0.5);
    }
    const qreal radius = kPaperRadius;
    // 몸체는 위젯 높이 전체 — 옆 입력칸과 위아래 테두리가 같은 줄에 온다. 예전에는 아래 1 px을 바깥 그림자
    // 자리로 비워 몸체가 1 px 짧게 보였다. 그림자는 아래 테두리 바로 위 한 줄로 옮겨 누를 수 있게 보이는 것만 남긴다
    // (12-19 사용자 결정 2안, 시안 ButtonBody 보드).
    const QRectF body = rect;
    const bool innerShadow = enabled && !pressed;
    if (!enabled) {
        if (!on)
            top = bottom = mix(tc[T::Btn], tc[T::Win], 0.5);
        border = mix(tc[T::BtnLine], tc[T::Win], 0.4);
    } else if (pressed) {
        top = bottom = quiet ? tc[T::Field] : mix(bottom, tc[T::Fg], pressAmount);
    } else {
        if (hover && quiet) {
            top = bottom = mix(tc[T::Win], tc[T::Fg], 0.08);
            border = tc[T::Fg3];
        } else if (hover) {
            top = mix(top, tc[T::Fg], hoverAmount);
            bottom = mix(bottom, tc[T::Fg], hoverAmount);
        }
    }
    QLinearGradient wash(body.topLeft(), body.bottomLeft());
    wash.setColorAt(0, top);
    wash.setColorAt(1, bottom);
    fillRounded(p, body, radius, wash);
    if (innerShadow) {
        // 테두리(마지막 줄) 바로 위 한 줄. 둥근 모서리 안쪽만 — 모서리 곡선과 겹치지 않는다.
        p->save();
        p->setRenderHint(QPainter::Antialiasing, true);
        p->setPen(QPen(x.shadow, 1.0, Qt::SolidLine, Qt::FlatCap));
        const qreal y = body.bottom() - 1.0;
        p->drawLine(QPointF(body.left() + radius, y), QPointF(body.right() - radius, y));
        p->restore();
    }
    strokeRounded(p, body, radius, border);
}

/// 시안3의 트리(폴더 트리 · 탐색)는 연한 강조 선택 — 파일 목록 · 표의 강조 채움과 구분한다.
bool softSelection(const QWidget *w, const ThemeColors &tc)
{
    // 가지가 있는 탐색 트리만 — 가지 없는 트리(작업 목록 같은 표)는 강조 채움 선택
    const auto *tree = qobject_cast<const QTreeView *>(w);
    return tc.isPaperFluent() && ((tree && tree->rootIsDecorated()) || boolProp(w, props::kSoftSelection));
}

/// 시안3 제목 띠 높이 — Carbon 시안 카드 머리(.card > .ch): 40, 제목은 본문 글자(15 px) semibold · 왼쪽 16.
/// (이전 보드 .pf-card h3: 36 · 13 px)
constexpr int kPaperCardHeader = 40;
constexpr int kPaperCardTitleX = 16;

bool paperTitledGroup(const QStyleOptionGroupBox *gb, const ThemeColors &tc)
{
    return tc.isPaperFluent() && !(gb->features & QStyleOptionFrame::Flat) && !gb->text.isEmpty();
}

QColor itemSelectionColor(const QStyleOption *opt, const QWidget *w, const ThemeColors &tc)
{
    const bool active = paneActive(opt, w);
    if (softSelection(w, tc))
        return active ? tc[T::AccentSoft] : tc[T::SelIn];
    return active ? tc[T::Sel] : tc[T::SelIn];
}

/// 시안3 파일 패널 탭 막대(fmPanelTabs) — 위쪽 가로 탭만.
bool paperPanelTabs(const QStyleOptionTab *tab, const QWidget *w, const ThemeColors &tc)
{
    return tc.isPaperFluent() && tabSide(tab->shape) == TabSide::North && boolProp(w, props::kPanelTabs);
}

/// 종이색 QTabBar 탭 사이 틈(시안 9b 4차 — .utab · .dtab margin-right 2). 탭은 줄 방향 끝 2 px 을 틈으로 품고
/// 몸 · 글자 · 탭 단추는 그 앞까지. 파일 패널 탭 막대도 같은 틈이다. 도크 탭(fmdock DockTab · SideTab)은 fmdock 이
/// 탭 크기 · 간격을 따로 재므로 제외한다.
int paperTabGap(const QWidget *w, const ThemeColors &tc)
{
    return tc.isPaperFluent() && qobject_cast<const QTabBar *>(w) ? kPanelTabGap : 0;
}

/// 탭 사각형에서 줄 방향 끝의 틈을 뺀다(가로 탭은 오른쪽, 세로 탭은 아래).
QRect withoutTabGap(const QRect &rect, QTabBar::Shape shape, int gap)
{
    return isVerticalTab(tabSide(shape)) ? rect.adjusted(0, 0, 0, -gap) : rect.adjusted(0, 0, -gap, 0);
}

/// Carbon 시안 바닥 줄(.df, 12-19): [보조 단추…] 빈칸 [취소 · 적용 · 주 단추]. QDialogButtonBox 의 Windows 배치
/// (확인 · 취소 · 적용 — 주 단추가 왼쪽)를 종이색에서만 이 순서로 다시 놓는다. Qt 의 다른 배치(Gnome 은 적용 · 취소 · 확인,
/// Mac 은 적용을 왼쪽으로)로는 같은 순서가 나오지 않는다.
/// - 왼쪽(보조): 도움말 · 초기화(기본값) · 동작 단추. 오른쪽: 위험(저장 안 함) · 취소/닫기 · 적용 · 그 밖 확인 · 주 단추.
/// - 주 단추 = fmRole primary(앱이 표시) → 첫 확인(Accept) 단추. 동작 단추라도 주 단추면 오른쪽 끝(검색 · 설정 복사).
/// - 예 · 아니요가 있는 상자(메시지 상자)는 Windows 순서(예 · 아니요 · 취소)를 그대로 둔다.
/// 기본 단추(Enter) · Esc · 단축키는 단추 · 상자 역할에 걸려 있어 순서와 상관없다. Tab 순서 · 포커스 대리는 Qt(layoutButtons)처럼 보이는 순서를
/// 따른다(왼쪽 → 오른쪽) — 본문 마지막 칸 다음이 바닥 첫 단추. 처음 포커스는 그대로: 본문에 입력이 없으면 QDialog 가 기본 단추에 준다.
/// 상자가 다시 배치하면(단추 추가 · 스타일 바뀜 — Qt 가 Windows 순서로 되돌린다) 앱 이벤트 필터가 LayoutRequest · Show 에서 다시 놓는다.
void orderPaperDialogButtons(QDialogButtonBox *box)
{
    auto *row = qobject_cast<QBoxLayout *>(box->layout());
    if (!row || box->orientation() != Qt::Horizontal || box->centerButtons())
        return;
    const QList<QAbstractButton *> buttons = box->buttons();
    if (buttons.isEmpty())
        return;
    QAbstractButton *primary = nullptr;
    for (QAbstractButton *b : buttons) {
        const QDialogButtonBox::ButtonRole role = box->buttonRole(b);
        if (role == QDialogButtonBox::YesRole || role == QDialogButtonBox::NoRole)
            return;
        if (!primary && buttonRole(b) == ButtonRole::Primary)
            primary = b;
    }
    // 기본 단추(isDefault)로는 고르지 않는다 — 대화상자에서 자동 기본 단추는 포커스를 받은 단추가 잠깐 기본이 되어
    // '모두 복사' · '업데이트 확인…' 같은 동작 단추가 주 단추로 오른쪽 끝에 가 버린다.
    for (QAbstractButton *b : buttons) {
        if (primary)
            break;
        if (box->buttonRole(b) == QDialogButtonBox::AcceptRole)
            primary = b;
    }
    // 묶음 순위: 0 ~ 2 왼쪽(도움말 · 초기화 · 동작), 3 ~ 7 오른쪽(위험 · 취소 · 적용 · 확인 · 주 단추). 같은 묶음 안은 지금 순서.
    const auto rank = [&](QWidget *w) {
        auto *b = qobject_cast<QAbstractButton *>(w);
        if (!b || !buttons.contains(b))
            return 6;
        if (b == primary)
            return 7;
        switch (box->buttonRole(b)) {
        case QDialogButtonBox::HelpRole: return 0;
        case QDialogButtonBox::ResetRole: return 1;
        case QDialogButtonBox::ActionRole: return 2;
        case QDialogButtonBox::DestructiveRole: return 3;
        case QDialogButtonBox::RejectRole: return 4;
        case QDialogButtonBox::ApplyRole: return 5;
        default: return 6;
        }
    };
    QList<QWidget *> current;
    QList<int> spacers;
    for (int i = 0; i < row->count(); ++i) {
        if (QWidget *w = row->itemAt(i)->widget())
            current.append(w);
        else
            spacers.append(i);
    }
    QList<QWidget *> wanted = current;
    std::stable_sort(wanted.begin(), wanted.end(), [&](QWidget *a, QWidget *b) { return rank(a) < rank(b); });
    const qsizetype left = std::count_if(wanted.cbegin(), wanted.cend(), [&](QWidget *w) { return rank(w) <= 2; });
    // Tab 순서: 단추끼리만 잇는다 — 첫 단추 뒤로 나머지를 차례로 옮기면 첫 단추가 묶음의 맨 앞 자리(본문 마지막 칸 다음)에 선다.
    // 상자 앞 위젯과 잇지 않는다(포커스를 받지 않는 상자 · 묶음 위젯에는 setTabOrder 가 듣지 않는다).
    const auto chainTabs = [&] {
        box->setFocusProxy(wanted.first());
        for (qsizetype i = 1; i < wanted.size(); ++i)
            QWidget::setTabOrder(wanted.at(i - 1), wanted.at(i));
    };
    if (wanted == current && spacers.size() == 1 && spacers.first() == left) {
        chainTabs();
        return;  // 이미 시안 순서 — 배치를 다시 놓으면 LayoutRequest 가 되풀이된다
    }
    while (QLayoutItem *item = row->takeAt(0))
        delete item;  // 단추 위젯은 상자가 그대로 가진다(QWidgetItem 만 지운다)
    for (qsizetype i = 0; i < wanted.size(); ++i) {
        if (i == left)
            row->addStretch();
        row->addWidget(wanted.at(i));
    }
    if (left == wanted.size())
        row->addStretch();
    chainTabs();
}

/// 패널 활성 속성(fmPaneActive)이 위쪽 어디에도 없으면 일반 탭 위젯 — 선택 탭 밑줄을 늘 강조색으로.
bool hasPaneProperty(const QWidget *w)
{
    for (const QWidget *p = w; p; p = p->parentWidget()) {
        if (p->property(props::kPaneActive).isValid())
            return true;
        if (p->isWindow())
            break;
    }
    return false;
}

/// 시안3 진행 막대 채움 — 위가 밝은 세로 워시.
QBrush progressBrush(const QRectF &r, const QColor &color, const ThemeColors &tc)
{
    if (!tc.isPaperFluent())
        return color;
    QLinearGradient wash(r.topLeft(), r.bottomLeft());
    wash.setColorAt(0, mix(color, QColor(0xFF, 0xFF, 0xFF), 0.20));
    wash.setColorAt(1, color);
    return wash;
}

QColor progressColor(const QStyleOption *opt, const QWidget *w, const ThemeColors &tc)
{
    const QString state = stringProp(opt, w, props::kProgressState);
    if (state == u"paused")
        return tc[T::Paused];
    if (state == u"error")
        return tc[T::Danger];
    return tc[T::Accent];
}

} // namespace

// =============================================================================================

FmStyle::FmStyle()
    : FmStyle(Design::Standard)
{
}

FmStyle::FmStyle(Design design)
    : QProxyStyle(u"Fusion"_s)
    , m_design(design)
{
    setObjectName(design == Design::PaperFluent ? u"PaperFluentStyle"_s : u"FmStyle"_s);
}

FmStyle::~FmStyle() = default;

const ThemeColors &FmStyle::colorsFor(const QWidget *widget, Design design)
{
    // 범위에 걸린 색이 다른 디자인 것이면 같은 변형의 이 디자인 색을 쓴다.
    const ThemeColors *scoped = ThemeScope::find(widget);
    if (scoped && scoped->design() == design)
        return *scoped;
    const ThemeManager &manager = ThemeManager::instance();
    return manager.colors(design, scoped ? scoped->variant() : manager.effectiveVariant());
}

void FmStyle::setAlwaysShowMnemonics(bool on)
{
    if (m_alwaysMnemonics == on)
        return;
    m_alwaysMnemonics = on;
    const auto windows = QApplication::topLevelWidgets();
    for (QWidget *w : windows)
        w->update();
}

QPalette FmStyle::standardPalette() const
{
    return ThemeManager::instance().colors().toPalette();
}

void FmStyle::polish(QWidget *widget)
{
    QProxyStyle::polish(widget);
    if (qobject_cast<QAbstractButton *>(widget) || qobject_cast<QComboBox *>(widget)
        || qobject_cast<QAbstractSpinBox *>(widget) || qobject_cast<QLineEdit *>(widget)
        || qobject_cast<QTabBar *>(widget) || qobject_cast<QScrollBar *>(widget)
        || qobject_cast<QHeaderView *>(widget) || qobject_cast<QMenuBar *>(widget)) {
        widget->setAttribute(Qt::WA_Hover, true);
    }
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
    // 메뉴의 둥근 모서리: 반투명 배경이 필요하다 (창을 만들기 전, 즉 polish 시점에 설정).
    // 합성 관리자가 없을 수 있는 X11/Wayland에서는 네모난 메뉴로 둔다.
    if (qobject_cast<QMenu *>(widget) && widget->isWindow())
        widget->setAttribute(Qt::WA_TranslucentBackground, true);
#endif

    // 목업: 열 머리글과 탭은 12 px. 종이색은 Carbon 시안 글자 체계(SPEC 규칙 5 — .lh · .tab · .utab 은 본문 15 px)를
    // 따라 본문 크기. 앱에서 따로 글꼴을 준 위젯은 건드리지 않는다
    // (스타일이 준 글꼴은 fmStyledFont로 표시해 두어 디자인을 바꿀 때 다시 건다).
    if ((qobject_cast<QHeaderView *>(widget) || qobject_cast<QTabBar *>(widget))
        && (!widget->testAttribute(Qt::WA_SetFont) || boolProp(widget, props::kStyledFont))) {
        const auto apply = [widget] {
            // 파일 패널 탭 막대(fmPanelTabs)도 본문 크기(시안 main .tab — 탭 줄 32 는 PanelTabStrip 이 탭 글자 높이로 잰다)
            const bool body = themeColorsFor(widget).isPaperFluent();
            if (boolProp(widget, props::kStyledFont))
                widget->setFont(pixelFont(widget->font(), body ? 15 : 12, widget->font().weight()));
        };
        widget->setProperty(props::kStyledFont, true);
        apply();
        // 디자인 재적용 시 중복 연결을 피하고 앱이 지정한 글꼴은 유지한다.
        if (!widget->property("fmRoleFontConnected").toBool()) {
            widget->setProperty("fmRoleFontConnected", true);
            QObject::connect(&ThemeManager::instance(), &ThemeManager::fontsChanged, widget, apply);
        }
    }
    polishItemView(widget);
    polishCalendarPart(widget);
    polishDockButton(widget);
    if (auto *box = qobject_cast<QDialogButtonBox *>(widget); box && colors(box).isPaperFluent())
        orderPaperDialogButtons(box);
}

void FmStyle::unpolish(QWidget *widget)
{
    if (boolProp(widget, props::kStyledFont)) {
        widget->setProperty(props::kStyledFont, QVariant());
        widget->setFont(QFont());
        widget->setAttribute(Qt::WA_SetFont, false);
    }
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
    if (qobject_cast<QMenu *>(widget) && widget->isWindow())
        widget->setAttribute(Qt::WA_TranslucentBackground, false);
#endif
    unpolishItemView(widget);
    unpolishCalendarPart(widget);
    QProxyStyle::unpolish(widget);
}

void FmStyle::polish(QApplication *app)
{
    QProxyStyle::polish(app);
    app->installEventFilter(this);
}

void FmStyle::unpolish(QApplication *app)
{
    app->removeEventFilter(this);
    QProxyStyle::unpolish(app);
}

void FmStyle::setAltDown(bool down, QObject *source)
{
    if (m_altDown == down)
        return;
    m_altDown = down;
    if (m_alwaysMnemonics)
        return;
    if (auto *w = qobject_cast<QWidget *>(source)) {
        if (QWidget *win = w->window())
            win->update();
    }
}

bool FmStyle::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::KeyPress: {
        const auto *ke = static_cast<QKeyEvent *>(event);
        if (ke->key() == Qt::Key_Alt && !(ke->modifiers() & ~Qt::AltModifier))
            setAltDown(true, watched);
        break;
    }
    case QEvent::KeyRelease:
        if (static_cast<QKeyEvent *>(event)->key() == Qt::Key_Alt)
            setAltDown(false, watched);
        break;
    case QEvent::WindowDeactivate:
    case QEvent::FocusOut:
        setAltDown(false, watched);
        break;
    case QEvent::LayoutRequest:
    case QEvent::Show:
        // 종이색 바닥 단추 순서 — QDialogButtonBox 가 다시 배치(단추 추가 · 스타일 바뀜)하면 Windows 순서로 돌아가므로 다시 놓는다
        if (auto *box = qobject_cast<QDialogButtonBox *>(watched); box && colors(box).isPaperFluent())
            orderPaperDialogButtons(box);
        break;
    default:
        break;
    }
    return QProxyStyle::eventFilter(watched, event);
}

// ---------------------------------------------------------------------------------------------
// 버튼

void FmStyle::drawButtonPanel(const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    if (!segmentOf(w).isEmpty()) {
        drawSegment(option, p, w);
        return;
    }
    const ThemeColors &tc = colors(w);
    if (isCellEditor(w)) {
        // 표 셀 안 단추 · 도구 단추: 셀의 입력 칸과 같은 평면 틀(눌림 · 펼침은 포커스처럼 강조)
        QStyle::State cell = option->state;
        if (cell & (State_Sunken | State_On))
            cell |= State_HasFocus;
        drawInputFrame(p, option->rect, cell, tc, isInvalid(w));
        return;
    }
    const QStyle::State s = option->state;
    const bool enabled = s & State_Enabled;
    const bool hover = s & State_MouseOver;
    const bool pressed = s & State_Sunken;
    const bool on = s & State_On;
    const ButtonRole role = buttonRole(w);
    const QRectF r = crisp(option->rect);

    if (role == ButtonRole::Link) {
        // 링크 단추: 패널 없음. 키보드 포커스만 2 px 둥근 링.
        if (enabled && keyboardFocus(s))
            strokeRounded(p, QRectF(option->rect).adjusted(1, 1, -1, -1), radiusOf(tc) - 1, tc[T::Focus], 2.0);
        return;
    }

    // 납작한 단추(QPushButton::setFlat)는 은은한 단추처럼 — 마우스 올림 · 누름 · 켬에만 바탕
    const auto *b = qstyleoption_cast<const QStyleOptionButton *>(option);
    const bool flat = b && (b->features & QStyleOptionButton::Flat);
    if (role == ButtonRole::Subtle || (flat && role == ButtonRole::Normal)) {
        if (enabled && (pressed || hover || on)) {
            const QColor bg = on ? tc[T::AccentSoft] : overlay(tc[T::Fg], pressed ? 0.12 : 0.07);
            fillRounded(p, r, radiusOf(tc), bg);
        } else if (!enabled && on) {
            fillRounded(p, r, radiusOf(tc), mix(tc[T::AccentSoft], tc[T::Win], 0.5));
        }
    } else if (tc.isPaperFluent()) {
        drawPaperButton(p, r, s, role, tc);
    } else {
        QColor bg = tc[T::Btn];
        QColor border = tc[T::BtnLine];
        qreal hoverAmount = 0.04;
        qreal pressAmount = 0.09;
        if (enabled && role == ButtonRole::Primary) {
            bg = border = tc[T::Accent];
            hoverAmount = 0.10;
            pressAmount = 0.18;
        } else if (enabled && role == ButtonRole::Danger) {
            bg = border = tc[T::DangerFill];
            hoverAmount = 0.10;
            pressAmount = 0.18;
        } else if (on) {
            // 켠 토글 — 사용 안 함이어도 켠 것이 보이게 흐린 강조 바탕
            bg = enabled ? tc[T::AccentSoft] : mix(tc[T::AccentSoft], tc[T::Win], 0.5);
        }
        if (!enabled)
            border = mix(tc[T::BtnLine], tc[T::Win], 0.4);
        else if (pressed)
            bg = mix(bg, tc[T::Fg], pressAmount);
        else if (hover)
            bg = mix(bg, tc[T::Fg], hoverAmount);
        fillRounded(p, r, radiusOf(tc), bg);
        strokeRounded(p, r, radiusOf(tc), border);
    }
    if (enabled && keyboardFocus(s))
        strokeRounded(p, QRectF(option->rect).adjusted(1, 1, -1, -1), radiusOf(tc) - 1, tc[T::Focus], 2.0);
}

void FmStyle::drawSegment(const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    const ThemeColors &tc = colors(w);
    const QString pos = segmentOf(w);
    const bool first = pos == u"first" || pos == u"only";
    const bool last = pos == u"last" || pos == u"only";
    const QStyle::State s = option->state;
    const bool enabled = s & State_Enabled;
    const bool on = s & State_On;

    QColor bg = on ? tc[T::AccentSoft] : tc[T::Btn];
    if (enabled && (s & State_Sunken))
        bg = mix(bg, tc[T::Fg], 0.09);
    else if (enabled && (s & State_MouseOver))
        bg = mix(bg, tc[T::Fg], 0.04);

    // 첫 조각이 아니면 왼쪽 테두리를 위젯 바깥(-0.5)으로 밀어 앞 조각의 오른쪽 테두리와 겹친다.
    QRectF r(option->rect);
    r.adjust(first ? 0.5 : -0.5, 0.5, -0.5, -0.5);
    const QPainterPath path = sidesPath(r, first ? radiusOf(tc) : 0.0, last ? radiusOf(tc) : 0.0);

    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    if (tc.isPaperFluent() && !on) {
        // 시안3: 켜지지 않은 조각은 단추와 같은 세로 워시
        const PaperFluentChrome x = paperFluentChrome(tc);
        const qreal amount = !enabled ? 0.0 : (s & State_Sunken) ? 0.09 : (s & State_MouseOver) ? 0.04 : 0.0;
        QLinearGradient wash(r.topLeft(), r.bottomLeft());
        wash.setColorAt(0, mix(x.buttonHi, tc[T::Fg], amount));
        wash.setColorAt(1, mix(x.buttonLo, tc[T::Fg], amount));
        p->fillPath(path, wash);
    } else {
        p->fillPath(path, bg);
    }
    p->setPen(QPen(enabled ? tc[T::BtnLine] : mix(tc[T::BtnLine], tc[T::Win], 0.4), 1.0));
    p->drawPath(path);
    if (!first && boolProp(w, props::kSegmentBreak)) {
        // 굵은 구분선: 앞 조각의 오른쪽 테두리 옆 두 열을 글자색 쪽으로 짙게 — 다른 조각 경계(1 px)와 구별된다.
        const QColor line = enabled ? mix(tc[T::BtnLine], tc[T::Fg], 0.45) : mix(tc[T::BtnLine], tc[T::Win], 0.2);
        p->setRenderHint(QPainter::Antialiasing, false);
        p->fillRect(QRect(option->rect.left(), option->rect.top(), 2, option->rect.height()), line);
        p->setRenderHint(QPainter::Antialiasing, true);
    }
    if (enabled && keyboardFocus(s)) {
        const QRectF fr = QRectF(option->rect).adjusted(first ? 2 : 1, 2, -2, -2);
        p->setPen(QPen(tc[T::Focus], 2.0));
        p->drawPath(sidesPath(fr, first ? radiusOf(tc) - 1 : 0.0, last ? radiusOf(tc) - 1 : 0.0));
    }
    p->restore();
}

void FmStyle::drawToolPanel(const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    if (!segmentOf(w).isEmpty()) {
        drawSegment(option, p, w);
        return;
    }
    if (!(option->state & State_AutoRaise)) {
        drawButtonPanel(option, p, w);
        return;
    }
    const ThemeColors &tc = colors(w);
    const QStyle::State s = option->state;
    if (!(s & State_Enabled))
        return;
    QColor bg;
    if (s & State_On)
        bg = tc[T::AccentSoft];
    else if (s & State_Sunken)
        bg = overlay(tc[T::Fg], 0.12);
    else if (s & State_MouseOver)
        bg = overlay(tc[T::Fg], 0.07);
    if (bg.isValid())
        fillRounded(p, crisp(option->rect), radiusOf(tc), bg);
    if (keyboardFocus(s))
        strokeRounded(p, QRectF(option->rect).adjusted(1, 1, -1, -1), radiusOf(tc) - 1, tc[T::Focus], 2.0);
}

// 도구 단추: 바탕은 한 덩어리(둥근 모서리). 분할이면 바탕이 보일 때 두 칸 사이 1 px 선과 눌린 칸만 더 짙게,
// 메뉴 달린 단추(분할 아님)는 오른쪽에 꺾쇠 — Qt 기본(오른쪽 아래 작은 화살표) 대신.
void FmStyle::drawToolButton(const QStyleOptionComplex *option, QPainter *p, const QWidget *w) const
{
    const auto *tb = qstyleoption_cast<const QStyleOptionToolButton *>(option);
    if (tb && dockButtonKind(w).isEmpty() && !segmentOf(w).isEmpty()) {
        // 세그먼트 조각은 도구 막대의 자동 올림 단추여도 늘 틀(테두리 · 워시)을 그린다 — 시안 .seg. 바탕 스타일은 자동 올림
        // 단추에 마우스를 올리기 전에는 판을 그리지 않아, 켜진 조각만 테두리가 보였다.
        QStyleOptionToolButton panel = *tb;
        panel.state = (panel.state & ~State_AutoRaise) | State_Raised;
        QProxyStyle::drawComplexControl(CC_ToolButton, &panel, p, w);
        return;
    }
    if (!tb || !dockButtonKind(w).isEmpty()) {
        QProxyStyle::drawComplexControl(CC_ToolButton, option, p, w);
        return;
    }
    const ThemeColors &tc = colors(w);
    const ToolButtonParts parts = toolButtonParts(proxy(), tb, w, kToolDropDown);
    const bool enabled = tb->state & State_Enabled;

    QStyleOptionToolButton panel = *tb;
    panel.state = parts.split ? tb->state & ~State_Sunken : parts.buttonState;
    drawToolPanel(&panel, p, w);
    if (parts.split && enabled) {
        const bool lit = !(tb->state & State_AutoRaise) || (tb->state & (State_MouseOver | State_Sunken | State_On));
        p->save();
        QPainterPath clip;
        clip.addRoundedRect(crisp(tb->rect), radiusOf(tc), radiusOf(tc));
        p->setClipPath(clip);
        for (const auto &[rect, state] : {std::pair{parts.button, parts.buttonState}, std::pair{parts.menu, parts.menuState}}) {
            if (state & State_Sunken)
                p->fillRect(rect, overlay(tc[T::Fg], 0.07));
        }
        p->restore();
        if (lit) {
            const int x = tb->direction == Qt::RightToLeft ? parts.menu.right() : parts.menu.left();
            p->fillRect(QRect(x, tb->rect.top() + 5, 1, tb->rect.height() - 10), tc[T::Line]);
        }
    }

    QStyleOptionToolButton label = *tb;
    const int fw = proxy()->pixelMetric(PM_DefaultFrameWidth, option, w);
    label.rect = parts.button.adjusted(fw, fw, -fw, -fw);
    label.state = parts.buttonState;
    proxy()->drawControl(CE_ToolButtonLabel, &label, p, w);

    if (parts.split || parts.dropDown) {
        const QPointF c = QRectF(parts.indicator).center() - QPointF(parts.dropDown ? 2 : 0, 0);
        drawChevron(p, c, 3.0, Qt::DownArrow, enabled ? tc[T::Fg2] : tc[T::Fg3]);
    }
}

void FmStyle::drawFocus(const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    const ThemeColors &tc = colors(w);
    if (isComboPopupView(w))
        return;  // 콤보 펼친 목록에는 커서 테두리가 없다(선택 겹침이 가리키는 항목)
    // 시안3 커서: 안쪽 2 px 외곽선(모서리 4). 강조 채움 선택 위에서는 강조 위 글자색.
    if (tc.isPaperFluent() && qobject_cast<const QAbstractItemView *>(w) && paneActive(option, w)) {
        const bool onFill = (option->state & State_Selected) && !softSelection(w, tc);
        strokeRounded(p, QRectF(option->rect).adjusted(1, 1, -1, -1), kPaperSmallRadius,
                      onFill ? tc[T::OnAccent] : tc[T::Focus], 2.0);
        return;
    }
    // 목록의 커서 (TC의 커서 막대 테두리)
    if (qobject_cast<const QAbstractItemView *>(w)) {
        p->save();
        const QRectF r = crisp(option->rect);
        if (paneActive(option, w)) {
            p->setPen(QPen(tc[T::Focus], 1.0));
        } else {
            QPen pen(tc[T::Fg3], 1.0);
            pen.setStyle(Qt::DashLine);
            p->setPen(pen);
        }
        p->setBrush(Qt::NoBrush);
        p->drawRect(r);
        p->restore();
        return;
    }
    if (!keyboardFocus(option->state))
        return;
    // 버튼 종류는 패널에서 이미 그렸다
    if (qobject_cast<const QAbstractButton *>(w) && !qobject_cast<const QCheckBox *>(w)
        && !qobject_cast<const QRadioButton *>(w))
        return;
    const qreal radius = isSwitch(w) ? (kSwitchHeight + 2) / 2.0 : radiusOf(tc);
    strokeRounded(p, QRectF(option->rect).adjusted(0.75, 0.75, -0.75, -0.75), radius, tc[T::Focus],
                  1.5);
}

// ---------------------------------------------------------------------------------------------
// 탭 · 머리글

void FmStyle::drawTabShape(const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option);
    if (!tab)
        return;
    const ThemeColors &tc = colors(w);
    const bool selected = tab->state & State_Selected;
    const bool hover = tab->state & State_MouseOver;
    // 위쪽 탭 모양으로 그리고 아래 · 왼쪽 · 오른쪽 탭은 좌표를 뒤집거나 돌린다(바깥 쪽이 둥글다).
    const TabSide side = tabSide(tab->shape);
    const QRectF r = QRectF(QPointF(0, 0), QSizeF(tabLocalSize(side, tab->rect))).adjusted(0.5, 0.5, -0.5, 0);

    p->save();
    p->setTransform(tabTransform(side, tab->rect), true);
    p->setRenderHint(QPainter::Antialiasing, true);
    if (paperPanelTabs(tab, w, tc)) {
        // 시안3 파일 패널 탭: 밑줄 탭만으로는 비활성 탭이 아래 줄의 라벨과 구별되지 않아 탭 모양을 준다.
        // 비활성 = 창 바탕 + 글자색 6 %(마우스 올림 10 %)의 채운 탭, 선택 탭보다 3 px 낮다.
        // 선택 = 목록 바탕 + 위 · 좌 · 우 1 px --line + 아래 2 px 밑줄. 오른쪽 2 px은 탭 사이 틈.
        const QSizeF size = tabLocalSize(side, tab->rect);
        const QRectF body(0, 0, size.width() - kPanelTabGap, size.height());
        if (selected) {
            p->fillPath(topRoundedPath(body, kPaperSmallRadius), tc[T::Surface]);
            const QRectF edge = body.adjusted(0.5, 0.5, -0.5, 0);
            QPainterPath outline;
            outline.moveTo(edge.left(), edge.bottom());
            outline.lineTo(edge.left(), edge.top() + kPaperSmallRadius);
            outline.arcTo(QRectF(edge.left(), edge.top(), 2 * kPaperSmallRadius, 2 * kPaperSmallRadius), 180, -90);
            outline.lineTo(edge.right() - kPaperSmallRadius, edge.top());
            outline.arcTo(QRectF(edge.right() - 2 * kPaperSmallRadius, edge.top(), 2 * kPaperSmallRadius,
                                 2 * kPaperSmallRadius), 90, -90);
            outline.lineTo(edge.right(), edge.bottom());
            p->strokePath(outline, QPen(tc[T::Line], 1.0));
            const bool lit = paneActiveProperty(w) || !hasPaneProperty(w);
            p->fillRect(QRectF(body.left(), body.bottom() - 2.0, body.width(), 2.0), lit ? tc[T::Accent] : tc[T::BtnLine]);
        } else {
            const bool hot = hover && (tab->state & State_Enabled);
            p->fillPath(topRoundedPath(body.adjusted(0, kPanelTabDrop, 0, 0), kPaperSmallRadius),
                        mix(tc[T::Win], tc[T::Fg], hot ? 0.10 : 0.06));
        }
        p->restore();
        return;
    }
    if (tc.isPaperFluent()) {
        // 시안3 밑줄 탭: 선택 = 목록 바탕(위 모서리 4) + 아래 2 px 밑줄(비활성 패널은 테두리 색).
        // QTabBar(대화상자 · 설정 탭)의 비활성 탭은 --tabq(창 바탕 + 글자색 6 %, 마우스 올림 10 %) 채움 + 위 모서리 4 —
        // 시안 9b(4차): 밑줄만으로는 비활성 탭이 아래 내용의 레이블과 구별되지 않는다. 줄 방향 끝 2 px 은 탭 사이 틈.
        // fmdock 영역 탭(fmDockTab)도 같은 채움 — 시안 9b · 9c 의 비활성 .dtab. 도크 탭 사이 2 px 은 탭 줄(DockTabBar, tabGap)이 둔다.
        // 선택 탭 · 포커스 영역 강조선 · × 규칙은 그대로. 자동 숨김 사이드바 탭(SideTab)은 마우스 올림 겹침만.
        const int gap = paperTabGap(w, tc);
        const QRectF body = r.adjusted(0, 0, -gap, 0);
        const bool hot = hover && (tab->state & State_Enabled);
        if (selected) {
            p->fillPath(topRoundedPath(body, kPaperSmallRadius), tc[T::Surface]);
            const bool lit = paneActiveProperty(w) || !hasPaneProperty(w);
            p->fillRect(QRectF(body.left(), body.bottom() - 2.0, body.width(), 2.0), lit ? tc[T::Accent] : tc[T::BtnLine]);
        } else if (gap > 0 || boolProp(w, props::kDockTab)) {
            p->fillPath(topRoundedPath(body, kPaperSmallRadius), mix(tc[T::Win], tc[T::Fg], hot ? 0.10 : 0.06));
        } else if (hot) {
            p->fillPath(topRoundedPath(r.adjusted(0, 2, 0, 0), kPaperSmallRadius), overlay(tc[T::Fg], 0.05));
        }
        p->restore();
        return;
    }
    if (selected) {
        // 선택 탭은 목록 바탕색으로 아래 내용과 이어진다 (아래 구분선을 덮음).
        p->fillPath(topRoundedPath(r, cardRadiusOf(tc)), tc[T::Surface]);
        QPainterPath edge;
        edge.moveTo(r.left(), r.bottom() + 0.5);
        edge.lineTo(r.left(), r.top() + cardRadiusOf(tc));
        edge.arcTo(QRectF(r.left(), r.top(), 2 * cardRadiusOf(tc), 2 * cardRadiusOf(tc)), 180, -90);
        edge.lineTo(r.right() - cardRadiusOf(tc), r.top());
        edge.arcTo(QRectF(r.right() - 2 * cardRadiusOf(tc), r.top(), 2 * cardRadiusOf(tc), 2 * cardRadiusOf(tc)), 90,
                   -90);
        edge.lineTo(r.right(), r.bottom() + 0.5);
        p->setPen(QPen(tc[T::Line], 1.0));
        p->setBrush(Qt::NoBrush);
        p->drawPath(edge);
        // 활성 패널: 선택 탭 안쪽 위에 강조색 2 px (목업 .pane.on .tab.is-on)
        if (paneActiveProperty(w)) {
            p->setClipPath(topRoundedPath(r.adjusted(0.5, 0.5, -0.5, 0), cardRadiusOf(tc) - 0.5));
            p->fillRect(QRectF(r.left(), r.top(), r.width(), 2.5), tc[T::Accent]);
        }
    } else if (hover && (tab->state & State_Enabled)) {
        p->fillPath(topRoundedPath(r.adjusted(0, 2, 0, -1), cardRadiusOf(tc)), overlay(tc[T::Fg], 0.05));
    }
    p->restore();
}

void FmStyle::drawHeaderSection(const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    const auto *h = qstyleoption_cast<const QStyleOptionHeader *>(option);
    if (!h)
        return;
    const ThemeColors &tc = colors(w);
    QColor bg = tc[T::Head];
    if (h->state & State_Sunken)
        bg = mix(bg, tc[T::Fg], 0.08);
    else if ((h->state & State_MouseOver) && (h->state & State_Enabled))
        bg = mix(bg, tc[T::Fg], 0.04);
    const QRect r = h->rect;
    if (tc.isPaperFluent() && h->orientation == Qt::Horizontal) {
        // 시안3 머리글 워시 --head → --alt (마우스 올림 · 누름은 두 색을 같이 짙게)
        const qreal amount = (h->state & State_Sunken) ? 0.08
                           : ((h->state & State_MouseOver) && (h->state & State_Enabled)) ? 0.04
                                                                                          : 0.0;
        QLinearGradient wash(QRectF(r).topLeft(), QRectF(r).bottomLeft());
        wash.setColorAt(0, mix(tc[T::Head], tc[T::Fg], amount));
        wash.setColorAt(1, mix(tc[T::Alt], tc[T::Fg], amount));
        p->fillRect(r, wash);
    } else {
        p->fillRect(r, bg);
    }
    if (h->orientation == Qt::Horizontal) {
        p->fillRect(QRect(r.left(), r.bottom(), r.width(), 1), tc[T::Line]);
        // 칸 구분선: 시안3은 구분선(--line) — 그리드 색(--grid)은 머리글 워시(--head → --alt)와 거의 같아 보이지 않는다
        // (Carbon 시안 9b: 열 머리글 칸 사이 구분선).
        if (h->position != QStyleOptionHeader::End && h->position != QStyleOptionHeader::OnlyOneSection)
            p->fillRect(QRect(r.right(), r.top(), 1, r.height() - 1), tc.isPaperFluent() ? tc[T::Line] : tc[T::Grid]);
    } else {
        p->fillRect(QRect(r.right(), r.top(), 1, r.height()), tc[T::Line]);
        p->fillRect(QRect(r.left(), r.bottom(), r.width() - 1, 1), tc[T::Grid]);
    }
}

// ---------------------------------------------------------------------------------------------
// 메뉴

void FmStyle::drawMenuBarItem(const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    const auto *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
    if (!mi)
        return;
    const ThemeColors &tc = colors(w);
    const bool enabled = mi->state & State_Enabled;
    const bool active = (mi->state & State_Selected) && enabled;
    const bool down = (mi->state & State_Sunken) && enabled;
    const QRect r = mi->rect;
    if (active || down) {
        const int itemHeight = std::max(tc.isPaperFluent() ? kPaperMenuBarItemHeight : kMenuBarItemHeight, mi->fontMetrics.height() + 4);
        QRectF bg = QRectF(r).adjusted(0, (r.height() - itemHeight) / 2.0, 0, -(r.height() - itemHeight) / 2.0);
        fillRounded(p, bg, radiusOf(tc), overlay(tc[T::Fg], down ? 0.10 : 0.06));
    }
    // 아이콘 + 글(fm::ui::MenuBar) — Qt 기본은 아이콘만
    drawMenuBarItemContents(p, mi, proxy(), w, enabled ? tc[T::Fg] : tc[T::Fg3]);
}

void FmStyle::drawMenuItem(const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    const auto *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
    if (!mi)
        return;
    const ThemeColors &tc = colors(w);
    const QRect r = mi->rect;

    if (mi->menuItemType == QStyleOptionMenuItem::Separator) {
        if (!mi->text.isEmpty()) {
            p->save();
            p->setFont(mi->font);
            p->setPen(tc[T::Fg3]);
            p->drawText(r.adjusted(10, 0, -10, 0), Qt::AlignLeading | Qt::AlignVCenter, mi->text);
            p->restore();
            return;
        }
        p->fillRect(QRect(r.left() + 8, r.center().y(), r.width() - 16, 1), tc[T::Grid]);
        return;
    }
    if (mi->menuItemType == QStyleOptionMenuItem::EmptyArea)
        return;

    const bool enabled = mi->state & State_Enabled;
    const bool selected = (mi->state & State_Selected) && enabled;
    if (selected)
        fillRounded(p, QRectF(r).adjusted(0, 1, 0, -1), radiusOf(tc), overlay(tc[T::Fg], 0.07));

    // 체크 · 아이콘 열. 시안3에서 아이콘이 있는 메뉴(maxIconWidth)는 시안 12차 칸 — menuColumns 참고
    const MenuColumns columns = menuColumns(proxy(), mi, w, tc);
    const QRect column(r.left() + columns.iconLeft, r.top(), columns.iconWidth, r.height());
    const bool checkable = mi->checkType != QStyleOptionMenuItem::NotCheckable;
    if (checkable && mi->checked) {
        if (mi->checkType == QStyleOptionMenuItem::Exclusive) {
            p->save();
            p->setRenderHint(QPainter::Antialiasing, true);
            p->setPen(Qt::NoPen);
            p->setBrush(enabled ? tc[T::Fg] : tc[T::Fg3]);
            p->drawEllipse(QRectF(column).center(), 3.0, 3.0);
            p->restore();
        } else {
            QRectF box(0, 0, 14, 14);
            box.moveCenter(QRectF(column).center());
            drawCheckMark(p, box, enabled ? tc[T::Fg] : tc[T::Fg3], 1.5);
        }
    } else if (!mi->icon.isNull()) {
        const QIcon::Mode mode = enabled ? QIcon::Normal : QIcon::Disabled;
        const int iconX = columns.slot ? column.left() : column.center().x() - 8;
        mi->icon.paint(p, QRect(iconX, column.center().y() - 8, 16, 16), Qt::AlignCenter, mode);
    }

    // 글자 · 단축키
    QString text = mi->text;
    QString shortcut;
    if (const qsizetype tab = text.indexOf(u'\t'); tab >= 0) {
        shortcut = text.mid(tab + 1);
        text = text.left(tab);
    }
    const bool subMenu = mi->menuItemType == QStyleOptionMenuItem::SubMenu;
    const int left = r.left() + columns.textLeft;
    const QRect textRect(left, r.top(), r.right() - 12 - left - (subMenu ? 12 : 0), r.height());

    int flags = Qt::AlignVCenter | Qt::AlignLeft | Qt::TextSingleLine | Qt::TextShowMnemonic;
    if (!proxy()->styleHint(SH_UnderlineShortcut, mi, w))
        flags |= Qt::TextHideMnemonic;

    p->save();
    p->setFont(mi->font);
    p->setPen(enabled ? tc[T::Fg] : tc[T::Fg3]);
    p->drawText(textRect, flags, text);
    if (!shortcut.isEmpty()) {
        // 시안(.mi .k): 종이색은 단축키를 보조 글자 12 px 로 — 명령 글자(15 px)보다 한 단계 작게 오른쪽 정렬
        if (tc.isPaperFluent())
            p->setFont(pixelFont(mi->font, kPaperMenuShortcutPx));
        p->setPen(enabled ? tc[T::Fg3] : mix(tc[T::Fg3], tc[T::Surface], 0.4));
        p->drawText(textRect, Qt::AlignVCenter | Qt::AlignRight | Qt::TextSingleLine, shortcut);
    }
    p->restore();

    if (subMenu)
        drawChevron(p, QPointF(r.right() - 12, QRectF(r).center().y()), 3.5, Qt::RightArrow,
                    enabled ? tc[T::Fg2] : tc[T::Fg3]);
}

// ---------------------------------------------------------------------------------------------
// 진행 막대 · 틀

void FmStyle::drawProgress(ControlElement element, const QStyleOption *option, QPainter *p,
                           const QWidget *w) const
{
    const auto *pb = qstyleoption_cast<const QStyleOptionProgressBar *>(option);
    if (!pb)
        return;
    const ThemeColors &tc = colors(w);
    const bool horizontal = pb->state & State_Horizontal;
    const QRectF g(pb->rect);
    const qreal radius = (horizontal ? g.height() : g.width()) / 2.0;

    if (element == CE_ProgressBarGroove) {
        QColor groove = tc[T::Grid];
        if (w) {
            // 테마 팔레트가 아닌 바탕(예: Qt Designer의 폼) 위에서도 홈이 보이도록
            const QColor bg = w->palette().color(w->backgroundRole());
            const double wanted = std::min(detail::contrast(groove, tc[T::Win]), 1.15);
            if (detail::contrast(groove, bg) < wanted)
                groove = detail::pushUntil(groove, tc[T::Fg3], bg, wanted);
        }
        if (tc.isPaperFluent()) {
            // 시안3 홈: 단추 아래 색 + 1 px 구분선
            fillRounded(p, crisp(pb->rect), radius, paperFluentChrome(tc).buttonLo);
            strokeRounded(p, crisp(pb->rect), radius, tc[T::Line]);
        } else {
            fillRounded(p, g, radius, groove);
        }
        return;
    }
    if (element == CE_ProgressBarLabel) {
        if (!pb->textVisible || pb->text.isEmpty())
            return;
        p->save();
        p->setPen((pb->state & State_Enabled) ? tc[T::Fg2] : tc[T::Fg3]);
        p->drawText(pb->rect, Qt::AlignVCenter | Qt::AlignRight, pb->text);
        p->restore();
        return;
    }

    // CE_ProgressBarContents
    const QColor color = (pb->state & State_Enabled) ? progressColor(pb, w, tc) : tc[T::Fg3];
    if (pb->minimum == pb->maximum) {
        // 진행률을 알 수 없음 — 30 % 구간이 왼쪽에서 오른쪽으로 흐른다. 위상(0 ~ 1)은 fm::ui::ProgressBar가
        // 동적 속성 fmBusyPhase로 넘긴다. 속성이 없으면(일반 QProgressBar) 가운데에 멈춰 있다.
        const QVariant phase = w ? w->property(props::kBusyPhase) : QVariant();
        const qreal start = phase.isValid() ? -0.30 + 1.30 * phase.toReal() : 0.35;
        QRectF seg = horizontal ? QRectF(g.left() + g.width() * start, g.top(), g.width() * 0.30, g.height())
                                : QRectF(g.left(), g.top() + g.height() * start, g.width(), g.height() * 0.30);
        seg = seg.intersected(g);
        if (!seg.isEmpty()) {
            p->save();
            QPainterPath clip;
            clip.addRoundedRect(g, radius, radius);
            p->setClipPath(clip);
            fillRounded(p, seg, radius, progressBrush(seg, color, tc));
            p->restore();
        }
        return;
    }
    const double span = double(pb->maximum) - double(pb->minimum);
    const double fraction = std::clamp((double(pb->progress) - double(pb->minimum)) / span, 0.0, 1.0);
    if (fraction <= 0.0)
        return;
    QRectF chunk = g;
    if (horizontal) {
        const qreal length = std::max(g.height(), g.width() * fraction);
        const bool reversed = pb->invertedAppearance != (pb->direction == Qt::RightToLeft);
        if (reversed)
            chunk.setLeft(g.right() - length);
        else
            chunk.setWidth(length);
    } else {
        const qreal length = std::max(g.width(), g.height() * fraction);
        const bool fromTop = pb->invertedAppearance != !pb->bottomToTop;
        if (fromTop)
            chunk.setHeight(length);
        else
            chunk.setTop(g.bottom() - length);
    }
    fillRounded(p, chunk, radius, progressBrush(chunk, color, tc));
}

void FmStyle::drawShapedFrame(const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    const auto *f = qstyleoption_cast<const QStyleOptionFrame *>(option);
    if (!f)
        return;
    const ThemeColors &tc = colors(w);
    if (isFooter(w)) {
        // 대화상자 버튼 영역 — --foot 바탕 + 위 1 px --line
        p->fillRect(f->rect, tc[T::Foot]);
        p->fillRect(QRect(f->rect.left(), f->rect.top(), f->rect.width(), 1), tc[T::Line]);
        return;
    }
    if (boolProp(w, props::kCard)) {
        const QRectF r = crisp(f->rect);
        fillRounded(p, r, cardRadiusOf(tc), tc[T::Surface]);
        strokeRounded(p, r, cardRadiusOf(tc), tc[T::Line]);
        return;
    }
    switch (f->frameShape) {
    case QFrame::NoFrame:
        return;
    case QFrame::HLine:
        p->fillRect(QRect(f->rect.left(), f->rect.center().y(), f->rect.width(), 1), tc[T::Line]);
        return;
    case QFrame::VLine:
        p->fillRect(QRect(f->rect.center().x(), f->rect.top(), 1, f->rect.height()), tc[T::Line]);
        return;
    default:
        if (f->lineWidth > 0)
            outlineRect(p, f->rect, tc[T::Line]);
        return;
    }
}

// ---------------------------------------------------------------------------------------------
// Qt 표준 위젯 — 목업이 없어 Windows 11 컨트롤을 토큰 색으로 옮겼다.

// 도구 상자: 펼침 머리(Expander) — --head 바탕 · 아래 --line, 왼쪽 꺾쇠(열림 = 아래), 열린 칸 글자는 굵게.
void FmStyle::drawToolBoxTab(ControlElement element, const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    const auto *tb = qstyleoption_cast<const QStyleOptionToolBox *>(option);
    if (!tb)
        return;
    const ThemeColors &tc = colors(w);
    const QStyle::State s = tb->state;
    const bool enabled = s & State_Enabled;
    const bool selected = s & State_Selected;
    const QRect r = tb->rect;

    if (element == CE_ToolBoxTabShape) {
        QColor bg = tc[T::Head];
        if (enabled && (s & State_Sunken))
            bg = mix(bg, tc[T::Fg], 0.08);
        else if (enabled && (s & State_MouseOver))
            bg = mix(bg, tc[T::Fg], 0.04);
        p->fillRect(r, bg);
        p->fillRect(QRect(r.left(), r.bottom(), r.width(), 1), tc[T::Line]);
        if (enabled && keyboardFocus(s))
            strokeRounded(p, QRectF(r).adjusted(1, 1, -1, -1), radiusOf(tc) - 1, tc[T::Focus], 2.0);
        return;
    }

    const QRect chevron = visualRect(tb->direction, r, QRect(r.left() + 6, r.top(), 16, r.height()));
    const Qt::ArrowType closed = tb->direction == Qt::RightToLeft ? Qt::LeftArrow : Qt::RightArrow;
    drawChevron(p, QRectF(chevron).center(), 3.5, selected ? Qt::DownArrow : closed,
                enabled ? tc[T::Fg2] : tc[T::Fg3]);
    int left = r.left() + 28;
    if (!tb->icon.isNull()) {
        const int icon = proxy()->pixelMetric(PM_SmallIconSize, tb, w);
        const QRect ir = visualRect(tb->direction, r, QRect(left, r.top() + (r.height() - icon) / 2, icon, icon));
        tb->icon.paint(p, ir, Qt::AlignCenter, enabled ? QIcon::Normal : QIcon::Disabled);
        left += icon + 6;
    }
    const QRect textRect = visualRect(tb->direction, r, QRect(left, r.top(), r.right() - 8 - left, r.height()));
    int flags = Qt::AlignVCenter | Qt::TextSingleLine | Qt::TextShowMnemonic
              | (tb->direction == Qt::RightToLeft ? Qt::AlignRight : Qt::AlignLeft);
    if (!proxy()->styleHint(SH_UnderlineShortcut, tb, w))
        flags |= Qt::TextHideMnemonic;
    p->save();
    QFont f = p->font();
    if (selected)
        f.setWeight(QFont::DemiBold);
    p->setFont(f);
    p->setPen(enabled ? tc[T::Fg] : tc[T::Fg3]);
    p->drawText(textRect, flags, QFontMetrics(f).elidedText(tb->text, Qt::ElideRight, textRect.width()));
    p->restore();
}

// 슬라이더: 4 px 둥근 홈(채운 쪽 강조색), 지름 20 원 손잡이 안에 강조색 점(마우스 올림 크게, 누름 작게).
void FmStyle::drawSlider(const QStyleOptionComplex *option, QPainter *p, const QWidget *w) const
{
    const auto *sl = qstyleoption_cast<const QStyleOptionSlider *>(option);
    if (!sl)
        return;
    const ThemeColors &tc = colors(w);
    const bool enabled = sl->state & State_Enabled;
    const bool horizontal = sl->orientation == Qt::Horizontal;
    const QRect handle = proxy()->subControlRect(CC_Slider, sl, SC_SliderHandle, w);
    const int handleLength = horizontal ? handle.width() : handle.height();
    const QPointF hc = QRectF(handle).center();
    const QRectF r(sl->rect);

    if ((sl->subControls & SC_SliderTickmarks) && sl->tickPosition != QSlider::NoTicks) {
        const QColor tick = enabled ? tc[T::Fg3] : mix(tc[T::Fg3], tc[T::Win], 0.5);
        const bool mirrored = horizontal && sl->direction == Qt::RightToLeft;
        for (const int pos : sliderTickPositions(sl, handleLength)) {
            if (horizontal) {
                const int x = mirrored ? sl->rect.right() - pos : sl->rect.left() + pos;
                if (sl->tickPosition & QSlider::TicksAbove)
                    p->fillRect(QRect(x, handle.top() - 4, 1, 3), tick);
                if (sl->tickPosition & QSlider::TicksBelow)
                    p->fillRect(QRect(x, handle.bottom() + 2, 1, 3), tick);
            } else {
                const int y = sl->rect.top() + pos;
                if (sl->tickPosition & QSlider::TicksLeft)
                    p->fillRect(QRect(handle.left() - 4, y, 3, 1), tick);
                if (sl->tickPosition & QSlider::TicksRight)
                    p->fillRect(QRect(handle.right() + 2, y, 3, 1), tick);
            }
        }
    }

    // 홈은 손잡이 가운데가 움직이는 구간. 채운 쪽은 최솟값 쪽(QCommonStyle과 같이 upsideDown · 방향으로 정한다).
    const qreal half = handleLength / 2.0;
    QRectF groove;
    QRectF filled;
    if (horizontal) {
        groove = QRectF(r.left() + half, hc.y() - kSliderTrack / 2, r.width() - 2 * half, kSliderTrack);
        const bool minAtLeft = sl->upsideDown == (sl->direction == Qt::RightToLeft);
        filled = minAtLeft ? QRectF(groove.left(), groove.top(), hc.x() - groove.left(), kSliderTrack)
                           : QRectF(hc.x(), groove.top(), groove.right() - hc.x(), kSliderTrack);
    } else {
        groove = QRectF(hc.x() - kSliderTrack / 2, r.top() + half, kSliderTrack, r.height() - 2 * half);
        filled = sl->upsideDown ? QRectF(groove.left(), hc.y(), kSliderTrack, groove.bottom() - hc.y())
                                : QRectF(groove.left(), groove.top(), kSliderTrack, hc.y() - groove.top());
    }
    const QColor track = mix(tc[T::Fg3], tc[T::Win], 0.45);
    fillRounded(p, groove, kSliderTrack / 2, enabled ? track : mix(track, tc[T::Win], 0.5));
    if (filled.width() > 0 && filled.height() > 0)
        fillRounded(p, filled, kSliderTrack / 2, enabled ? tc[T::Accent] : tc[T::Fg3]);

    const bool active = sl->activeSubControls & SC_SliderHandle;
    const bool pressed = enabled && active && (sl->state & State_Sunken);
    const bool hover = enabled && active && (sl->state & State_MouseOver);
    const bool focus = enabled && keyboardFocus(sl->state);
    QRectF knob(0, 0, kSliderHandle - 1, kSliderHandle - 1);
    knob.moveCenter(hc);
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    p->setPen(QPen(focus ? tc[T::Focus] : enabled ? tc[T::BtnLine] : mix(tc[T::BtnLine], tc[T::Win], 0.4),
                   focus ? 2.0 : 1.0));
    p->setBrush(enabled ? tc[T::Field] : tc[T::Win]);
    p->drawEllipse(focus ? knob.adjusted(0.5, 0.5, -0.5, -0.5) : knob);
    p->setPen(Qt::NoPen);
    p->setBrush(enabled ? tc[T::Accent] : tc[T::Fg3]);
    const qreal dot = pressed ? 4.0 : hover ? 6.0 : 5.0;
    p->drawEllipse(hc, dot, dot);
    p->restore();
}

// 다이얼: 원형 슬라이더 — 300° 홈(채운 쪽 강조색) 위에 슬라이더와 같은 손잡이, 바깥에 눈금.
void FmStyle::drawDial(const QStyleOptionComplex *option, QPainter *p, const QWidget *w) const
{
    const auto *d = qstyleoption_cast<const QStyleOptionSlider *>(option);
    if (!d)
        return;
    const ThemeColors &tc = colors(w);
    const bool enabled = d->state & State_Enabled;
    const bool hover = enabled && (d->state & State_MouseOver);
    const bool focus = enabled && keyboardFocus(d->state);
    const QRectF r(d->rect);
    const QPointF c = r.center();
    const bool notches = d->subControls & SC_DialTickmarks;
    const qreal outer = std::min(r.width(), r.height()) / 2.0 - 1.0;
    const qreal knobRadius = 7.0;
    const qreal ring = outer - (notches ? 12.0 : 8.0);
    if (ring < 4.0)
        return;

    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    if (notches) {
        p->setPen(QPen(enabled ? tc[T::Fg3] : mix(tc[T::Fg3], tc[T::Win], 0.5), 1.0));
        for (const DialNotch &n : dialNotches(d)) {
            const QPointF dir(std::cos(n.angle), -std::sin(n.angle));
            p->drawLine(c + dir * (outer - (n.major ? 4.0 : 2.0)), c + dir * outer);
        }
    }
    const QRectF arc(c.x() - ring, c.y() - ring, 2 * ring, 2 * ring);
    const QColor track = mix(tc[T::Fg3], tc[T::Win], 0.45);
    QPen pen(enabled ? track : mix(track, tc[T::Win], 0.5), kSliderTrack, Qt::SolidLine, Qt::RoundCap);
    p->setPen(pen);
    p->setBrush(Qt::NoBrush);
    const qreal angle = dialAngle(d);
    if (d->dialWrapping) {
        p->drawEllipse(arc);
    } else {
        p->drawArc(arc, 240 * 16, -300 * 16);
        // 최솟값(240°)에서 지금 값까지
        const int span = qRound((angle * 180.0 / std::numbers::pi - 240.0) * 16.0);
        if (span != 0) {
            pen.setColor(enabled ? tc[T::Accent] : tc[T::Fg3]);
            p->setPen(pen);
            p->drawArc(arc, 240 * 16, span);
        }
    }
    const QPointF k = c + QPointF(ring * std::cos(angle), -ring * std::sin(angle));
    p->setPen(QPen(focus ? tc[T::Focus] : enabled ? tc[T::BtnLine] : mix(tc[T::BtnLine], tc[T::Win], 0.4),
                   focus ? 2.0 : 1.0));
    p->setBrush(enabled ? tc[T::Field] : tc[T::Win]);
    p->drawEllipse(k, knobRadius - 0.5, knobRadius - 0.5);
    p->setPen(Qt::NoPen);
    p->setBrush(enabled ? tc[T::Accent] : tc[T::Fg3]);
    p->drawEllipse(k, hover ? 3.5 : 3.0, hover ? 3.5 : 3.0);
    p->restore();
}

// MDI 창 제목 표시줄: 창 바탕 · 12 px 제목(비활성 창은 흐리게), 오른쪽에 붙인 36 px 단추(닫기는 위험색).
void FmStyle::drawTitleBar(const QStyleOptionComplex *option, QPainter *p, const QWidget *w) const
{
    const auto *tb = qstyleoption_cast<const QStyleOptionTitleBar *>(option);
    if (!tb)
        return;
    const ThemeColors &tc = colors(w);
    const bool active = tb->state & State_Active;
    // 시안3: 활성 창은 파란 제목 워시 + 밝은 글자, 비활성은 시안1처럼 창 바탕
    const bool wash = tc.isPaperFluent() && active;
    const PaperFluentChrome x = paperFluentChrome(tc);
    if (wash) {
        QLinearGradient g(QRectF(tb->rect).topLeft(), QRectF(tb->rect).bottomLeft());
        g.setColorAt(0, x.titleTop);
        g.setColorAt(1, x.titleBottom);
        p->fillRect(tb->rect, g);
    } else {
        p->fillRect(tb->rect, tc[T::Win]);
    }

    if ((tb->subControls & SC_TitleBarSysMenu) && !tb->icon.isNull()) {
        const QRect ir = proxy()->subControlRect(CC_TitleBar, tb, SC_TitleBarSysMenu, w);
        tb->icon.paint(p, ir, Qt::AlignCenter, active ? QIcon::Normal : QIcon::Disabled);
    }
    if ((tb->subControls & SC_TitleBarLabel) && !tb->text.isEmpty()) {
        const QRect label = proxy()->subControlRect(CC_TitleBar, tb, SC_TitleBarLabel, w);
        p->save();
        QFont f = p->font();
        f = pixelFont(f, 12);
        f.setWeight(wash ? QFont::DemiBold : QFont::Normal);
        p->setFont(f);
        p->setPen(wash ? x.titleFg : active ? tc[T::Fg] : tc[T::Fg3]);
        p->drawText(label, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine,
                    QFontMetrics(f).elidedText(tb->text, Qt::ElideRight, label.width()));
        p->restore();
    }

    struct Btn { SubControl sc; ChromeGlyph glyph; };
    const Btn buttons[] = {{SC_TitleBarMinButton, ChromeGlyph::Minimize},
                           {SC_TitleBarMaxButton, ChromeGlyph::Maximize},
                           {SC_TitleBarNormalButton, ChromeGlyph::Restore},
                           {SC_TitleBarCloseButton, ChromeGlyph::Close}};
    for (const Btn &b : buttons) {
        if (!(tb->subControls & b.sc))
            continue;
        const QRect r = proxy()->subControlRect(CC_TitleBar, tb, b.sc, w);
        if (r.isEmpty())
            continue;
        const bool on = tb->activeSubControls & b.sc;
        const bool pressed = on && (tb->state & State_Sunken);
        const bool hover = on && (tb->state & State_MouseOver);
        QColor glyph = wash ? x.titleFg : active ? tc[T::Fg] : tc[T::Fg3];
        if (b.sc == SC_TitleBarCloseButton && (hover || pressed)) {
            p->fillRect(r, pressed ? mix(tc[T::DangerFill], tc[T::Fg], 0.15) : tc[T::DangerFill]);
            glyph = tc[T::OnDanger];
        } else if (hover || pressed) {
            p->fillRect(r, wash ? overlay(x.titleFg, pressed ? 0.24 : 0.14) : overlay(tc[T::Fg], pressed ? 0.12 : 0.07));
            glyph = wash ? x.titleFg : tc[T::Fg];
        }
        QRectF box(0, 0, 16, 16);
        box.moveCenter(QRectF(r).center());
        paintChromeGlyph(p, b.glyph, box, glyph, false);
    }
}

// 최대화한 MDI 창이 메뉴 막대에 두는 단추 묶음: 제목 표시줄 단추와 같은 모양을 둥근 겹침으로.
void FmStyle::drawMdiControls(const QStyleOptionComplex *option, QPainter *p, const QWidget *w) const
{
    const ThemeColors &tc = colors(w);
    const bool enabled = option->state & State_Enabled;
    struct Btn { SubControl sc; ChromeGlyph glyph; };
    const Btn buttons[] = {{SC_MdiMinButton, ChromeGlyph::Minimize},
                           {SC_MdiNormalButton, ChromeGlyph::Restore},
                           {SC_MdiCloseButton, ChromeGlyph::Close}};
    for (const Btn &b : buttons) {
        if (!(option->subControls & b.sc))
            continue;
        const QRect r = proxy()->subControlRect(CC_MdiControls, option, b.sc, w);
        if (r.isEmpty())
            continue;
        const bool on = enabled && (option->activeSubControls & b.sc);
        const bool pressed = on && (option->state & State_Sunken);
        const bool hover = on && (option->state & State_MouseOver);
        QColor glyph = enabled ? tc[T::Fg2] : tc[T::Fg3];
        if (b.sc == SC_MdiCloseButton && (hover || pressed)) {
            fillRounded(p, QRectF(r), radiusOf(tc), pressed ? mix(tc[T::DangerFill], tc[T::Fg], 0.15) : tc[T::DangerFill]);
            glyph = tc[T::OnDanger];
        } else if (hover || pressed) {
            fillRounded(p, QRectF(r), radiusOf(tc), overlay(tc[T::Fg], pressed ? 0.12 : 0.07));
            glyph = tc[T::Fg];
        }
        QRectF box(0, 0, 16, 16);
        box.moveCenter(QRectF(r).center());
        paintChromeGlyph(p, b.glyph, box, glyph, false);
    }
}

// 도크 제목 줄(07 §4.2): 창 바탕 · 아래 1 px Line, 12 px DemiBold 제목(비활성 Fg2 · 활성 Fg),
// 활성 도크면 위 2 px 강조색(패널 탭 줄의 활성 표시와 같음). 세로 제목 줄은 돌려 그린다(글자는 아래에서 위로).
void FmStyle::drawDockTitle(const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    const auto *dw = qstyleoption_cast<const QStyleOptionDockWidget *>(option);
    if (!dw)
        return;
    const ThemeColors &tc = colors(w);
    const bool active = dockActive(w);
    QRect r = dw->rect;
    QRect text = proxy()->subElementRect(SE_DockWidgetTitleBarText, dw, w);
    p->save();
    if (dw->verticalTitleBar) {
        text = QRect(r.bottom() - text.bottom(), text.left() - r.left(), text.height(), text.width());
        p->translate(r.left(), r.bottom() + 1);
        p->rotate(-90);
        r = QRect(0, 0, r.height(), r.width());
    }
    p->fillRect(r, tc.isPaperFluent() ? tc[T::Alt] : tc[T::Win]);  // 시안3 도크 제목은 --alt
    p->fillRect(QRect(r.left(), r.bottom(), r.width(), 1), tc[T::Line]);
    if (active)
        p->fillRect(QRect(r.left(), r.top(), r.width(), 2), tc[T::Accent]);
    if (!dw->title.isEmpty() && text.width() > 0) {
        QFont f = p->font();
        f = pixelFont(f, 12);
        f.setWeight(QFont::DemiBold);
        p->setFont(f);
        p->setPen(!(dw->state & State_Enabled) ? tc[T::Fg3] : active ? tc[T::Fg] : tc[T::Fg2]);
        p->drawText(text, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine | Qt::TextHideMnemonic,
                    QFontMetrics(f).elidedText(dw->title, Qt::ElideRight, text.width()));
    }
    p->restore();
}

// 도크 제목 줄 단추: 22 × 22 둥근 겹침(마우스 올림 7 % · 누름 12 %), 기호 16(Fg2 → 올림 Fg).
void FmStyle::drawDockButton(const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    const ThemeColors &tc = colors(w);
    const QStyle::State s = option->state;
    const bool enabled = s & State_Enabled;
    const bool pressed = enabled && (s & (State_Sunken | State_On));
    const bool hover = enabled && (s & (State_Raised | State_MouseOver));
    const QRectF r(option->rect);
    if (pressed || hover)
        fillRounded(p, r, radiusOf(tc), overlay(tc[T::Fg], pressed ? 0.12 : 0.07));
    QRectF box(0, 0, 16, 16);
    box.moveCenter(r.center());
    paintChromeGlyph(p, dockButtonGlyph(dockButtonKind(w)), box,
                     !enabled ? tc[T::Fg3] : (pressed || hover) ? tc[T::Fg] : tc[T::Fg2], false);
}

// =============================================================================================
// drawPrimitive

void FmStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *p,
                            const QWidget *w) const
{
    applyPreviewState(option, w);
    const ThemeColors &tc = colors(w);

    switch (element) {
    case PE_PanelButtonCommand:
    case PE_PanelButtonBevel:
        drawButtonPanel(option, p, w);
        return;
    case PE_FrameDefaultButton:
    case PE_FrameButtonTool:
    case PE_FrameButtonBevel:
    case PE_IndicatorButtonDropDown:
        return;
    case PE_PanelButtonTool:
        if (!dockButtonKind(w).isEmpty())
            drawDockButton(option, p, w);
        else
            drawToolPanel(option, p, w);
        return;
    case PE_PanelStatusBar:
        // 종이색 창 상태 표시줄(Carbon 시안 .sbar): 창 바탕 + 위 1 px 구분선 — 위의 기능 키 막대(--foot)와 띠를 나눈다
        if (tc.isPaperFluent()) {
            p->fillRect(option->rect, tc[T::Win]);
            p->fillRect(QRect(option->rect.left(), option->rect.top(), option->rect.width(), 1), tc[T::Line]);
            return;
        }
        break;
    case PE_FrameDockWidget: {
        // 떠 있는 도크(사용자 제목 줄) · 자동 숨김 펼친 창의 틀: 창 바탕 + 1 px 선
        const QRect r = option->rect;
        p->fillRect(r, tc[T::Win]);
        outlineRect(p, r, dockActive(w) ? tc[T::Line] : tc[T::Grid]);
        return;
    }
    case PE_IndicatorDockWidgetResizeHandle: {
        // 도크 분할선: 평소 비움, 마우스 올림이면 가운데 2 px 강조색
        if (!(option->state & State_MouseOver))
            return;
        const QRect r = option->rect;
        if (r.width() < r.height())
            p->fillRect(QRect(r.center().x(), r.top(), 2, r.height()), tc[T::Accent]);
        else
            p->fillRect(QRect(r.left(), r.center().y(), r.width(), 2), tc[T::Accent]);
        return;
    }
    case PE_FrameFocusRect:
        drawFocus(option, p, w);
        return;

    case PE_PanelLineEdit:
        if (const auto *f = qstyleoption_cast<const QStyleOptionFrame *>(option)) {
            if (f->lineWidth > 0) {
                drawInputFrame(p, f->rect, f->state, tc, isInvalid(w));
            } else if (isItemViewEditor(w)) {
                // 항목 보기의 칸 편집기: 입력 바탕 + 강조색 1 px 테두리. 글자 자리는 칸과 같게 둔다.
                p->fillRect(f->rect, tc[T::Field]);
                outlineRect(p, f->rect, tc[T::Accent]);
            } else {
                // 스핀 · 콤보 상자 안의 편집기는 바깥 상자가 바탕을 이미 칠했다.
                const QWidget *parent = w ? w->parentWidget() : nullptr;
                if (!qobject_cast<const QAbstractSpinBox *>(parent) && !qobject_cast<const QComboBox *>(parent))
                    p->fillRect(f->rect, f->palette.base());
            }
        }
        return;
    case PE_FrameLineEdit:
        return;

    case PE_IndicatorCheckBox:
        if (isSwitch(w))
            drawSwitch(p, option->rect, option->state, tc);
        else
            drawCheckIndicator(p, option->rect, option->state, tc);
        return;
    case PE_IndicatorItemViewItemCheck:
        drawCheckIndicator(p, option->rect, option->state, tc);
        return;
    case PE_IndicatorRadioButton:
        drawRadioIndicator(p, option->rect, option->state, tc);
        return;

    case PE_IndicatorArrowUp:
    case PE_IndicatorArrowDown:
    case PE_IndicatorArrowLeft:
    case PE_IndicatorArrowRight: {
        const Qt::ArrowType dir = element == PE_IndicatorArrowUp     ? Qt::UpArrow
                                : element == PE_IndicatorArrowDown   ? Qt::DownArrow
                                : element == PE_IndicatorArrowLeft   ? Qt::LeftArrow
                                                                     : Qt::RightArrow;
        const qreal size = std::clamp(std::min(option->rect.width(), option->rect.height()) / 4.0, 2.5, 4.0);
        drawChevron(p, QRectF(option->rect).center(), size, dir,
                    (option->state & State_Enabled) ? tc[T::Fg2] : tc[T::Fg3]);
        return;
    }
    case PE_IndicatorHeaderArrow:
        if (const auto *h = qstyleoption_cast<const QStyleOptionHeader *>(option)) {
            if (h->sortIndicator == QStyleOptionHeader::None)
                return;
            // QHeaderView는 오름차순을 SortDown으로 넘긴다. 목업은 오름차순에 위쪽 꺾쇠.
            drawChevron(p, QRectF(option->rect).center(), 3.2,
                        h->sortIndicator == QStyleOptionHeader::SortDown ? Qt::UpArrow : Qt::DownArrow,
                        tc[T::Fg3]);
        }
        return;
    case PE_IndicatorBranch:
        if (option->state & State_Children)
            drawChevron(p, QRectF(option->rect).center(), 3.2,
                        (option->state & State_Open) ? Qt::DownArrow : Qt::RightArrow, tc[T::Fg3]);
        return;

    case PE_PanelItemViewItem:
        if (const auto *v = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
            if (isComboPopupView(w)) {
                // 콤보 펼친 목록: 메뉴 항목처럼 안쪽 둥근 겹침(선택 = 마우스가 가리키는 항목)
                if (v->state & State_Selected)
                    fillRounded(p, crisp(v->rect.adjusted(3, 1, -3, -1)), radiusOf(tc), overlay(tc[T::Fg], 0.07));
                return;
            }
            if (v->state & State_Selected) {
                if (softSelection(w, tc) && !qobject_cast<const QTreeView *>(w)) {
                    // 시안3 범주 목록: 연한 강조 둥근 바탕 + 앞쪽 3 px 강조 막대(트리는 행 전체를 칠한다)
                    const QRectF r = QRectF(v->rect).adjusted(2, 1, -2, -1);
                    fillRounded(p, r, kPaperSmallRadius, itemSelectionColor(v, w, tc));
                    if (paneActive(v, w))
                        fillRounded(p, QRectF(v->direction == Qt::RightToLeft ? r.right() - 3 : r.left(), r.top() + 4, 3, r.height() - 8), 1.5, tc[T::Accent]);
                    return;
                }
                p->fillRect(v->rect, itemSelectionColor(v, w, tc));
                return;
            }
            if (v->backgroundBrush.style() != Qt::NoBrush)
                p->fillRect(v->rect, v->backgroundBrush);
            // 마우스 올림: 목록 바탕에 글자색 4.5 %. 트리는 행 바탕(PE_PanelItemViewRow)과 같은 색을 겹쳐도 되게 불투명.
            if (itemHover(v, w))
                p->fillRect(v->rect, mix(v->palette.color(QPalette::Base), tc[T::Fg], 0.045));
        }
        return;
    case PE_PanelItemViewRow:
        if (const auto *v = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
            if ((v->state & State_Selected)
                && proxy()->styleHint(SH_ItemView_ShowDecorationSelected, option, w))
                p->fillRect(v->rect, itemSelectionColor(v, w, tc));
            else if (itemHover(v, w))
                p->fillRect(v->rect, mix(v->palette.color(QPalette::Base), tc[T::Fg], 0.045));
            else if (v->features & QStyleOptionViewItem::Alternate)
                p->fillRect(v->rect, tc[T::Alt]);
        }
        return;
    case PE_IndicatorItemViewItemDrop: {
        // 끌어 놓기 위치: 항목 사이는 강조색 2 px 선(시작 쪽 작은 고리), 항목 위는 강조색 테두리 + 옅은 채움.
        const QRect r = option->rect;
        if (r.height() == 0 || r.width() == 0) {
            const bool horizontal = r.height() == 0;
            p->fillRect(horizontal ? QRect(r.left() + 6, r.top() - 1, std::max(0, r.width() - 6), 2)
                                   : QRect(r.left() - 1, r.top() + 6, 2, std::max(0, r.height() - 6)),
                        tc[T::Accent]);
            p->save();
            p->setRenderHint(QPainter::Antialiasing, true);
            p->setPen(QPen(tc[T::Accent], 1.5));
            p->setBrush(option->palette.base());
            p->drawEllipse(horizontal ? QPointF(r.left() + 3, r.top()) : QPointF(r.left(), r.top() + 3), 2.75, 2.75);
            p->restore();
        } else {
            fillRounded(p, crisp(r), radiusOf(tc), withAlpha(tc[T::Accent], 0.10));
            strokeRounded(p, crisp(r, 1.5), radiusOf(tc), tc[T::Accent], 1.5);
        }
        return;
    }
    case PE_IndicatorColumnViewArrow:
        // 열 보기의 하위 항목 표시 — 트리 가지와 같은 꺾쇠
        if (const auto *v = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
            const bool enabled = v->state & State_Enabled;
            drawChevron(p, QRectF(v->rect).center(), 3.2, v->direction == Qt::RightToLeft ? Qt::LeftArrow : Qt::RightArrow,
                        !enabled ? tc[T::Fg3] : (v->state & State_Selected) ? tc[T::Fg] : tc[T::Fg3]);
        }
        return;

    case PE_PanelMenu: {
        if (boolProp(w, props::kOwnPanel))
            return;  // 그림자 있는 메뉴(fm::ui::Menu)는 바탕을 직접 그린다
        const bool rounded = w && w->testAttribute(Qt::WA_TranslucentBackground);
        if (rounded)
            fillRounded(p, crisp(option->rect), cardRadiusOf(tc), tc[T::Surface]);
        else
            p->fillRect(option->rect, tc[T::Surface]);
        return;
    }
    case PE_FrameMenu: {
        if (boolProp(w, props::kOwnPanel))
            return;
        const bool rounded = w && w->testAttribute(Qt::WA_TranslucentBackground);
        if (rounded) {
            strokeRounded(p, crisp(option->rect), cardRadiusOf(tc), tc[T::Line]);
        } else {
            outlineRect(p, option->rect, tc[T::Line]);
        }
        return;
    }
    case PE_PanelMenuBar:
        return;
    case PE_PanelTipLabel:
        if (tc.isPaperFluent()) {
            // 시안3: 크림 도구 설명(--tip-bg · --tip-line)
            const PaperFluentChrome x = paperFluentChrome(tc);
            p->fillRect(option->rect, x.tipBg);
            outlineRect(p, option->rect, x.tipLine);
            return;
        }
        p->fillRect(option->rect, tc[T::Surface]);
        outlineRect(p, option->rect, tc[T::Line]);
        return;

    case PE_FrameTabBarBase:
        if (const auto *tb = qstyleoption_cast<const QStyleOptionTabBarBase *>(option)) {
            p->fillRect(tabBaseLine(tabSide(tb->shape), tb->rect), tc[T::Line]);
            return;
        }
        break;
    case PE_FrameTabWidget:
        p->fillRect(option->rect, tc[T::Surface]);
        outlineRect(p, option->rect, tc[T::Line]);
        return;
    case PE_IndicatorTabClose: {
        // 탭 닫기 단추: 평소 Fg3 X, 선택 탭 · 마우스 올림이면 Fg. 마우스 올림 · 누름은 둥근 겹침.
        const QStyle::State s = option->state;
        const bool enabled = s & State_Enabled;
        const bool pressed = enabled && (s & State_Sunken);
        const bool hover = enabled && (s & (State_Raised | State_MouseOver));
        QRectF box(0, 0, kTabClose, kTabClose);
        box.moveCenter(QRectF(option->rect).center());
        if (pressed || hover)
            fillRounded(p, box, radiusOf(tc), overlay(tc[T::Fg], pressed ? 0.14 : 0.08));
        const QColor color = !enabled                                        ? tc[T::Fg3]
                           : (pressed || hover || (s & State_Selected))      ? tc[T::Fg]
                                                                             : tc[T::Fg3];
        paintChromeGlyph(p, ChromeGlyph::Close, box.adjusted(1, 1, -1, -1), color, false);
        return;
    }
    case PE_Frame:
        outlineRect(p, option->rect, tc[T::Line]);
        return;
    case PE_FrameWindow: {
        // MDI 창 틀: 제목 표시줄 아래 양옆 · 아래 띠를 창 바탕으로 메우고 바깥 1 px 선.
        const QRect r = option->rect;
        int width = proxy()->pixelMetric(PM_MdiSubWindowFrameWidth, option, w);
        if (const auto *f = qstyleoption_cast<const QStyleOptionFrame *>(option); f && f->lineWidth > 0)
            width = f->lineWidth;
        const int top = std::min(r.bottom() + 1, r.top() + proxy()->pixelMetric(PM_TitleBarHeight, option, w));
        const int bandHeight = r.bottom() + 1 - top;
        p->fillRect(QRect(r.left(), top, width, bandHeight), tc[T::Win]);
        p->fillRect(QRect(r.right() - width + 1, top, width, bandHeight), tc[T::Win]);
        p->fillRect(QRect(r.left(), r.bottom() - width + 1, r.width(), width), tc[T::Win]);
        outlineRect(p, r, (option->state & State_Active) ? tc[T::Line] : tc[T::Grid]);
        return;
    }
    case PE_FrameGroupBox: {
        const QRectF r = crisp(option->rect);
        fillRounded(p, r, cardRadiusOf(tc), tc[T::Surface]);
        strokeRounded(p, r, cardRadiusOf(tc), tc[T::Line]);
        return;
    }
    case PE_IndicatorToolBarSeparator: {
        const QRect r = option->rect;
        if (qobject_cast<const QComboBox *>(w)) {
            // 콤보 펼친 목록의 구분선(insertSeparator) — 폭 전체(좌우 6 안쪽)
            p->fillRect(QRect(r.left() + 6, r.center().y(), r.width() - 12, 1), tc[T::Line]);
            return;
        }
        if (option->state & State_Horizontal)
            p->fillRect(QRect(r.center().x(), r.center().y() - 10, 1, 20), tc[T::Line]);
        else
            p->fillRect(QRect(r.center().x() - 10, r.center().y(), 20, 1), tc[T::Line]);
        return;
    }
    case PE_PanelToolBar:
        return;
    case PE_PanelScrollAreaCorner:
        p->fillRect(option->rect, option->palette.base());
        return;
    default:
        break;
    }
    QProxyStyle::drawPrimitive(element, option, p, w);
}

// =============================================================================================
// drawControl

void FmStyle::drawControl(ControlElement element, const QStyleOption *option, QPainter *p,
                          const QWidget *w) const
{
    applyPreviewState(option, w);
    const ThemeColors &tc = colors(w);

    switch (element) {
    case CE_PushButtonBevel:
        if (const auto *b = qstyleoption_cast<const QStyleOptionButton *>(option)) {
            drawButtonPanel(b, p, w);
            if (b->features & QStyleOptionButton::HasMenu) {
                const QRect ar(b->rect.right() - 20, b->rect.top(), 14, b->rect.height());
                drawChevron(p, QRectF(ar).center(), 3.5, Qt::DownArrow,
                            buttonTextColor(b->state, buttonRole(w), false, tc));
            }
        }
        return;
    case CE_PushButtonLabel:
        if (const auto *b = qstyleoption_cast<const QStyleOptionButton *>(option)) {
            const bool segment = !segmentOf(w).isEmpty();
            const ButtonRole role = buttonRole(w);
            QStyleOptionButton copy = *b;
            QColor text = buttonTextColor(b->state, role, segment, tc);
            if (role == ButtonRole::Link) {
                text = !(b->state & State_Enabled)                          ? tc[T::Fg3]
                     : (b->state & (State_MouseOver | State_Sunken))        ? tc[T::Accent]
                                                                            : tc[T::AccentFg];
            }
            copy.palette.setColor(QPalette::ButtonText, text);
            if (b->features & QStyleOptionButton::HasMenu)
                copy.rect.adjust(0, 0, -14, 0);
            // 키 칩(fmKeyHint): 글자(+아이콘) 뒤 8 px에 칩 — 글자와 칩을 한 덩어리로 가운데 둔다.
            const QString keys = keyHintOf(w);
            QRect chipRect;
            if (!keys.isEmpty()) {
                const QSize chip = keyChipSize(keys);
                int labelWidth = b->fontMetrics.horizontalAdvance(plainText(b->text));
                if (!b->icon.isNull())
                    labelWidth += b->iconSize.width() + (segment ? 4 : kButtonIconGap);
                const int total = labelWidth + kKeyChipGap + chip.width();
                const int left = copy.rect.left() + (copy.rect.width() - total) / 2;
                copy.rect = QRect(left, copy.rect.top(), labelWidth, copy.rect.height());
                chipRect = QRect(left + labelWidth + kKeyChipGap, copy.rect.center().y() - chip.height() / 2 + 1,
                                 chip.width(), chip.height());
            }
            const bool bold = segment && (b->state & State_On);
            p->save();
            if (bold) {
                QFont f = p->font();
                f.setWeight(QFont::DemiBold);
                p->setFont(f);
            }
            if (segment || role == ButtonRole::Link || !drawIconTextButtonLabel(this, copy, p, w))
                QProxyStyle::drawControl(element, &copy, p, w);
            p->restore();
            if (chipRect.isValid()) {
                const bool filled = (b->state & State_Enabled)
                                    && (role == ButtonRole::Primary || role == ButtonRole::Danger);
                paintKeyChip(p, chipRect, keys, tc, filled ? KeyChipLook::OnFill : KeyChipLook::Normal);
            }
        }
        return;
    case CE_CheckBoxLabel:
    case CE_RadioButtonLabel:
        // 키 칩(fmKeyHint): 글자 뒤 8 px — 삭제 대화상자의 '휴지통으로 이동(R) [Del]'
        if (const QString keys = keyHintOf(w); !keys.isEmpty()) {
            if (const auto *b = qstyleoption_cast<const QStyleOptionButton *>(option)) {
                QProxyStyle::drawControl(element, option, p, w);
                int textWidth = b->fontMetrics.horizontalAdvance(plainText(b->text));
                if (!b->icon.isNull())
                    textWidth += b->iconSize.width() + 4;
                const QSize chip = keyChipSize(keys);
                paintKeyChip(p, QRect(b->rect.left() + textWidth + kKeyChipGap, b->rect.center().y() - chip.height() / 2 + 1,
                                      chip.width(), chip.height()),
                             keys, tc);
                return;
            }
        }
        break;
    case CE_ToolButtonLabel:
        if (!dockButtonKind(w).isEmpty())
            return;  // 도크 제목 줄 단추는 PE_PanelButtonTool에서 기호까지 그렸다
        if (const auto *tb = qstyleoption_cast<const QStyleOptionToolButton *>(option)) {
            const bool segment = !segmentOf(w).isEmpty();
            QStyleOptionToolButton copy = *tb;
            copy.palette.setColor(QPalette::ButtonText, buttonTextColor(tb->state, buttonRole(w), segment, tc));
            const bool bold = segment && (tb->state & State_On);
            p->save();
            if (bold) {
                QFont f = p->font();
                f.setWeight(QFont::DemiBold);
                p->setFont(f);
            }
            copy.rect = centeredToolButtonLabelRect(&copy, p);
            QProxyStyle::drawControl(element, &copy, p, w);
            p->restore();
        }
        return;

    case CE_CheckBox:
        // QCommonStyle은 여기서 subElementRect를 proxy() 없이 불러 스위치 배치가 무시된다 — 직접 배치.
        if (const auto *b = qstyleoption_cast<const QStyleOptionButton *>(option); b && isSwitch(w)) {
            QStyleOptionButton sub = *b;
            sub.rect = subElementRect(SE_CheckBoxIndicator, b, w);
            proxy()->drawPrimitive(PE_IndicatorCheckBox, &sub, p, w);
            sub.rect = subElementRect(SE_CheckBoxContents, b, w);
            proxy()->drawControl(CE_CheckBoxLabel, &sub, p, w);
            if (b->state & State_HasFocus) {
                QStyleOptionFocusRect focus;
                focus.QStyleOption::operator=(*b);
                focus.rect = subElementRect(SE_CheckBoxFocusRect, b, w);
                proxy()->drawPrimitive(PE_FrameFocusRect, &focus, p, w);
            }
            return;
        }
        break;
    case CE_ProgressBar:
        if (const auto *pb = qstyleoption_cast<const QStyleOptionProgressBar *>(option)) {
            QStyleOptionProgressBar sub = *pb;
            sub.rect = subElementRect(SE_ProgressBarGroove, pb, w);
            drawProgress(CE_ProgressBarGroove, &sub, p, w);
            sub.rect = subElementRect(SE_ProgressBarContents, pb, w);
            drawProgress(CE_ProgressBarContents, &sub, p, w);
            if (pb->textVisible) {
                sub.rect = subElementRect(SE_ProgressBarLabel, pb, w);
                drawProgress(CE_ProgressBarLabel, &sub, p, w);
            }
        }
        return;

    case CE_TabBarTabShape:
        drawTabShape(option, p, w);
        return;
    case CE_TabBarTabLabel:
        if (const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option)) {
            const bool selected = tab->state & State_Selected;
            if (paperPanelTabs(tab, w, tc)) {
                // 시안3 파일 패널 탭: 글자는 탭 몸(낮춘 비활성 탭 · 오른쪽 틈 제외) 가운데. 아이콘이 있으면
                // 왼쪽 12에 아이콘, 6 띄워 글자 — 폭은 Qt 계산(아이콘 + 4 + 좌우 14 × 2)과 같다.
                const bool enabled = tab->state & State_Enabled;
                const bool hot = !selected && enabled && (tab->state & State_MouseOver);
                const QRect body = tab->rect.adjusted(0, selected ? 0 : kPanelTabDrop, -kPanelTabGap, 0);
                QRect textRect = body;
                int align = Qt::AlignCenter;
                if (!tab->icon.isNull()) {
                    const QSize iconSize = tab->iconSize.isValid() ? tab->iconSize : QSize(16, 16);
                    const QRect iconRect(body.left() + kPanelTabIconX, body.top() + (body.height() - iconSize.height()) / 2,
                                         iconSize.width(), iconSize.height());
                    tab->icon.paint(p, visualRect(tab->direction, tab->rect, iconRect), Qt::AlignCenter,
                                    enabled ? QIcon::Normal : QIcon::Disabled, selected ? QIcon::On : QIcon::Off);
                    textRect.setLeft(iconRect.right() + 1 + kPanelTabIconGap);
                    align = Qt::AlignLeft | Qt::AlignVCenter;
                }
                p->save();
                if (selected) {
                    QFont f = p->font();
                    f.setWeight(QFont::DemiBold);
                    p->setFont(f);
                }
                int flags = visualAlignment(tab->direction, Qt::Alignment(align)) | Qt::TextShowMnemonic;
                if (!proxy()->styleHint(SH_UnderlineShortcut, tab, w))
                    flags |= Qt::TextHideMnemonic;
                p->setPen(!enabled ? tc[T::Fg3] : (selected || hot) ? tc[T::Fg] : tc[T::Fg2]);
                const QRect visualText = visualRect(tab->direction, tab->rect, textRect);
                p->drawText(visualText, flags,
                            p->fontMetrics().elidedText(tab->text, Qt::ElideRight, visualText.width(), Qt::TextShowMnemonic));
                p->restore();
                return;
            }
            QStyleOptionTab copy = *tab;
            copy.rect = withoutTabGap(tab->rect, tab->shape, paperTabGap(w, tc));  // 글자는 틈 앞 몸의 가운데
            const QColor fg = !(tab->state & State_Enabled) ? tc[T::Fg3] : selected ? tc[T::Fg] : tc[T::Fg2];
            copy.palette.setColor(QPalette::WindowText, fg);
            copy.palette.setColor(QPalette::ButtonText, fg);
            p->save();
            if (selected) {
                QFont f = p->font();
                f.setWeight(QFont::DemiBold);
                p->setFont(f);
            }
            QProxyStyle::drawControl(element, &copy, p, w);
            p->restore();
        }
        return;

    case CE_ToolBoxTabShape:
    case CE_ToolBoxTabLabel:
        drawToolBoxTab(element, option, p, w);
        return;

    case CE_DockWidgetTitle:
        drawDockTitle(option, p, w);
        return;

    case CE_Header:
        // QCommonStyle은 SE_HeaderLabel/SE_HeaderArrow를 proxy() 없이 불러 정렬 꺾쇠 위치가 무시된다.
        if (const auto *h = qstyleoption_cast<const QStyleOptionHeader *>(option)) {
            p->save();
            p->setClipRect(option->rect);
            drawHeaderSection(h, p, w);
            QStyleOptionHeader sub = *h;
            sub.rect = subElementRect(SE_HeaderLabel, h, w);
            if (sub.rect.isValid())
                proxy()->drawControl(CE_HeaderLabel, &sub, p, w);
            if (h->sortIndicator != QStyleOptionHeader::None) {
                sub.rect = subElementRect(SE_HeaderArrow, h, w);
                proxy()->drawPrimitive(PE_IndicatorHeaderArrow, &sub, p, w);
            }
            p->restore();
        }
        return;
    case CE_HeaderSection:
        drawHeaderSection(option, p, w);
        return;
    case CE_HeaderLabel:
        if (const auto *h = qstyleoption_cast<const QStyleOptionHeader *>(option)) {
            QStyleOptionHeader copy = *h;
            copy.palette.setColor(QPalette::ButtonText, tc[T::Fg2]);
            copy.palette.setColor(QPalette::WindowText, tc[T::Fg2]);
            QProxyStyle::drawControl(element, &copy, p, w);
        }
        return;
    case CE_HeaderEmptyArea:
        if (tc.isPaperFluent()) {
            QLinearGradient wash(QRectF(option->rect).topLeft(), QRectF(option->rect).bottomLeft());
            wash.setColorAt(0, tc[T::Head]);
            wash.setColorAt(1, tc[T::Alt]);
            p->fillRect(option->rect, wash);
        } else {
            p->fillRect(option->rect, tc[T::Head]);
        }
        p->fillRect(QRect(option->rect.left(), option->rect.bottom(), option->rect.width(), 1), tc[T::Line]);
        return;

    case CE_ItemViewItem:
        if (const auto *v = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
            // 목업: 선택 행은 바탕만 바뀌고 글자색은 그대로 (역상 선택은 3단계에서 따로)
            // 시안3: 활성 패널의 강조 채움 선택은 흰 글자(강조 위 글자), 트리의 연한 선택 · 비활성은 그대로
            QStyleOptionViewItem copy = *v;
            // (콤보 펼친 목록의 선택은 옅은 겹침이라 제외)
            const bool onFill = tc.isPaperFluent() && !softSelection(w, tc) && !isComboPopupView(w) && paneActive(v, w);
            for (const auto group : {QPalette::Active, QPalette::Inactive})
                copy.palette.setColor(group, QPalette::HighlightedText,
                                      onFill ? tc[T::OnAccent] : copy.palette.color(group, QPalette::Text));
            QProxyStyle::drawControl(element, &copy, p, w);
        }
        return;

    case CE_MenuBarItem:
        drawMenuBarItem(option, p, w);
        return;
    case CE_MenuBarEmptyArea:
    case CE_MenuEmptyArea:
    case CE_MenuHMargin:
    case CE_MenuVMargin:
        return;
    case CE_MenuItem:
        drawMenuItem(option, p, w);
        return;

    case CE_ProgressBarGroove:
    case CE_ProgressBarContents:
    case CE_ProgressBarLabel:
        drawProgress(element, option, p, w);
        return;

    case CE_ShapedFrame:
        drawShapedFrame(option, p, w);
        return;

    case CE_Splitter: {
        const QRect r = option->rect;
        if (option->state & State_Horizontal)
            p->fillRect(QRect(r.center().x(), r.top(), 1, r.height()), tc[T::Line]);
        else
            p->fillRect(QRect(r.left(), r.center().y(), r.width(), 1), tc[T::Line]);
        return;
    }
    case CE_ToolBar:
    case CE_FocusFrame:
        return;
    case CE_RubberBand: {
        p->save();
        p->setPen(tc[T::Accent]);
        p->setBrush(withAlpha(tc[T::Accent], 0.15));
        p->drawRect(option->rect.adjusted(0, 0, -1, -1));
        p->restore();
        return;
    }
    case CE_ColumnViewGrip: {
        // 열 보기의 열 크기 손잡이: 목록 바탕에 짧은 세로줄 두 개
        const QRect r = option->rect;
        p->fillRect(r, option->palette.base());
        const int h = std::max(4, r.height() * 2 / 5);
        const int top = r.top() + (r.height() - h) / 2;
        const int cx = r.center().x();
        p->fillRect(QRect(cx - 1, top, 1, h), tc[T::Fg3]);
        p->fillRect(QRect(cx + 2, top, 1, h), tc[T::Fg3]);
        return;
    }
    default:
        break;
    }
    QProxyStyle::drawControl(element, option, p, w);
}

// =============================================================================================
// drawComplexControl

void FmStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option,
                                 QPainter *p, const QWidget *w) const
{
    applyPreviewState(option, w);
    const ThemeColors &tc = colors(w);

    switch (control) {
    case CC_ComboBox:
        if (const auto *cb = qstyleoption_cast<const QStyleOptionComboBox *>(option)) {
            QStyle::State s = cb->state;
            if (cb->frame && tc.isPaperFluent() && !cb->editable && !isCellEditor(w)) {
                // 시안3: 고르기만 하는 콤보는 보통 단추와 같은 틀, 펼침 · 포커스는 아래 2 px 강조선
                drawPaperButton(p, crisp(cb->rect), s & ~State_On, ButtonRole::Normal, tc);
                const bool invalid = isInvalid(w);
                if ((s & State_Enabled) && (invalid || (s & (State_On | State_HasFocus)))) {
                    p->save();
                    p->setRenderHint(QPainter::Antialiasing, true);
                    QPainterPath clip;
                    clip.addRoundedRect(QRectF(cb->rect).adjusted(0, 0, 0, -1), kPaperRadius, kPaperRadius);
                    p->setClipPath(clip);
                    p->fillRect(QRectF(cb->rect.left(), cb->rect.bottom() - 2.0, cb->rect.width(), 2.0),
                                invalid ? tc[T::Danger] : tc[T::Accent]);
                    p->restore();
                }
            } else if (cb->frame) {
                if (s & State_On)  // 목록이 열려 있으면 포커스처럼 강조
                    s |= State_HasFocus;
                drawInputFrame(p, cb->rect, s, tc, isInvalid(w));
            } else {
                drawFramelessInput(p, cb->rect, s, tc);
            }
            const QRect arrow = proxy()->subControlRect(CC_ComboBox, cb, SC_ComboBoxArrow, w);
            drawChevron(p, QRectF(arrow).center() - QPointF(2, 0), 3.5, Qt::DownArrow,
                        (cb->state & State_Enabled) ? tc[T::Fg3] : tc[T::BtnLine]);
        }
        return;

    case CC_SpinBox:
        if (const auto *sb = qstyleoption_cast<const QStyleOptionSpinBox *>(option)) {
            QStyle::State s = sb->state;
            if (const auto *spin = qobject_cast<const QAbstractSpinBox *>(w); spin && spin->isReadOnly())
                s |= State_ReadOnly;
            if (sb->frame)
                drawInputFrame(p, sb->rect, s, tc, isInvalid(w));
            else
                drawFramelessInput(p, sb->rect, s & ~State_MouseOver, tc);
            if (sb->buttonSymbols == QAbstractSpinBox::NoButtons)
                return;
            for (const SubControl sc : {SC_SpinBoxUp, SC_SpinBoxDown}) {
                const QRect r = proxy()->subControlRect(CC_SpinBox, sb, sc, w);
                const auto step = sc == SC_SpinBoxUp ? QAbstractSpinBox::StepUpEnabled
                                                     : QAbstractSpinBox::StepDownEnabled;
                const bool enabled = (sb->state & State_Enabled) && (sb->stepEnabled & step);
                if (enabled && (sb->activeSubControls & sc)) {
                    const bool pressed = sb->state & State_Sunken;
                    fillRounded(p, QRectF(r).adjusted(1, 1, -1, -1), 3.0,
                                overlay(tc[T::Fg], pressed ? 0.12 : 0.06));
                }
                const QColor glyph = enabled ? tc[T::Fg2] : tc[T::BtnLine];
                if (sb->buttonSymbols == QAbstractSpinBox::PlusMinus)
                    drawPlusMinus(p, QRectF(r).center(), 3.0, sc == SC_SpinBoxUp, glyph);
                else
                    drawChevron(p, QRectF(r).center(), 3.0, sc == SC_SpinBoxUp ? Qt::UpArrow : Qt::DownArrow, glyph);
            }
        }
        return;

    case CC_ToolButton:
        drawToolButton(option, p, w);
        return;

    case CC_ScrollBar:
        if (const auto *sb = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
            // 바탕은 스크롤 영역 안쪽(목록이면 목록 바탕)과 같게
            const QAbstractScrollArea *area = scrollAreaOf(w);
            const QPalette::ColorRole role = area && area->viewport() ? area->viewport()->backgroundRole()
                                                                      : QPalette::Window;
            p->fillRect(sb->rect, sb->palette.brush(role));

            const QRect slider = proxy()->subControlRect(CC_ScrollBar, sb, SC_ScrollBarSlider, w);
            if (slider.isEmpty() || sb->minimum == sb->maximum)
                return;
            const bool horizontal = sb->orientation == Qt::Horizontal;
            const bool hover = sb->state & State_MouseOver;
            const bool pressed = (sb->activeSubControls & SC_ScrollBarSlider) && (sb->state & State_Sunken);
            const qreal thickness = (hover || pressed) ? (tc.isPaperFluent() ? 10.0 : 8.0) : 6.0;
            QRectF r(slider);
            if (horizontal) {
                r.setTop(r.center().y() - thickness / 2);
                r.setHeight(thickness);
                r.adjust(2, 0, -2, 0);
            } else {
                r.setLeft(r.center().x() - thickness / 2);
                r.setWidth(thickness);
                r.adjust(0, 2, 0, -2);
            }
            const QColor thumb = withAlpha(pressed ? tc[T::Fg2] : tc[T::Fg3], pressed ? 0.85 : hover ? 0.70 : 0.45);
            fillRounded(p, r, thickness / 2, thumb);
        }
        return;

    case CC_GroupBox:
        if (const auto *gb = qstyleoption_cast<const QStyleOptionGroupBox *>(option); gb && paperTitledGroup(gb, tc)) {
            // 시안3: 카드(모서리 8) 안 위쪽에 제목 띠 — --alt → --surface 워시 + 아래 1 px 그리드 선
            const QRectF card = crisp(gb->rect);
            fillRounded(p, card, kPaperCardRadius, tc[T::Surface]);
            p->save();
            QPainterPath clip;
            clip.addRoundedRect(card, kPaperCardRadius, kPaperCardRadius);
            p->setClipPath(clip);
            const int bandHeight = std::max(kPaperCardHeader, gb->fontMetrics.height() + 4);
            const QRectF band(card.left(), card.top(), card.width(), bandHeight);
            QLinearGradient wash(band.topLeft(), band.bottomLeft());
            wash.setColorAt(0, tc[T::Alt]);
            wash.setColorAt(1, tc[T::Surface]);
            p->fillRect(band, wash);
            // 머리 아래 선: 시안 .ch 아래 선(--bs1 = Line)
            p->fillRect(QRectF(card.left(), card.top() + bandHeight - 1, card.width(), 1), tc[T::Line]);
            p->restore();
            strokeRounded(p, card, kPaperCardRadius, tc[T::Line]);
            const QRect lr = proxy()->subControlRect(CC_GroupBox, gb, SC_GroupBoxLabel, w);
            int flags = Qt::AlignLeft | Qt::AlignVCenter | Qt::TextShowMnemonic | Qt::TextSingleLine;
            if (!proxy()->styleHint(SH_UnderlineShortcut, gb, w))
                flags |= Qt::TextHideMnemonic;
            p->save();
            QFont f = p->font();
            f = pixelFont(f, 15);
            f.setWeight(QFont::DemiBold);
            p->setFont(f);
            p->setPen((gb->state & State_Enabled) ? tc[T::Fg] : tc[T::Fg3]);
            p->drawText(lr, flags, gb->text);
            p->restore();
            if (gb->subControls & SC_GroupBoxCheckBox) {
                QStyleOptionButton box;
                box.QStyleOption::operator=(*gb);
                box.rect = proxy()->subControlRect(CC_GroupBox, gb, SC_GroupBoxCheckBox, w);
                drawCheckIndicator(p, box.rect, box.state, tc);
            }
            return;
        }
        if (const auto *gb = qstyleoption_cast<const QStyleOptionGroupBox *>(option)) {
            if (gb->subControls & SC_GroupBoxFrame) {
                const QRect fr = proxy()->subControlRect(CC_GroupBox, gb, SC_GroupBoxFrame, w);
                if (gb->features & QStyleOptionFrame::Flat) {
                    // 납작(setFlat): 카드 없이 제목 아래 1 px 선만
                    p->fillRect(QRect(fr.left(), fr.top(), fr.width(), 1), tc[T::Line]);
                } else {
                    const QRectF r = crisp(fr);
                    fillRounded(p, r, cardRadiusOf(tc), tc[T::Surface]);
                    strokeRounded(p, r, cardRadiusOf(tc), tc[T::Line]);
                }
            }
            if ((gb->subControls & SC_GroupBoxLabel) && !gb->text.isEmpty()) {
                const QRect lr = proxy()->subControlRect(CC_GroupBox, gb, SC_GroupBoxLabel, w);
                int flags = Qt::AlignLeft | Qt::AlignVCenter | Qt::TextShowMnemonic | Qt::TextSingleLine;
                if (!proxy()->styleHint(SH_UnderlineShortcut, gb, w))
                    flags |= Qt::TextHideMnemonic;
                p->save();
                QFont f = p->font();
                f.setWeight(QFont::DemiBold);
                p->setFont(f);
                p->setPen((gb->state & State_Enabled) ? tc[T::Fg] : tc[T::Fg3]);
                p->drawText(lr, flags, gb->text);
                p->restore();
            }
            if (gb->subControls & SC_GroupBoxCheckBox) {
                QStyleOptionButton box;
                box.QStyleOption::operator=(*gb);
                box.rect = proxy()->subControlRect(CC_GroupBox, gb, SC_GroupBoxCheckBox, w);
                drawCheckIndicator(p, box.rect, box.state, tc);
            }
        }
        return;

    case CC_Slider:
        drawSlider(option, p, w);
        return;
    case CC_Dial:
        drawDial(option, p, w);
        return;
    case CC_TitleBar:
        drawTitleBar(option, p, w);
        return;
    case CC_MdiControls:
        drawMdiControls(option, p, w);
        return;

    default:
        break;
    }
    QProxyStyle::drawComplexControl(control, option, p, w);
}

// =============================================================================================
// 영역 · 크기

QRect FmStyle::subElementRect(SubElement element, const QStyleOption *option, const QWidget *w) const
{
    switch (element) {
    case SE_PushButtonContents:
        return option->rect.adjusted(4, 2, -4, -2);
    case SE_PushButtonFocusRect:
        return option->rect;

    case SE_LineEditContents:
        if (const auto *f = qstyleoption_cast<const QStyleOptionFrame *>(option); f && f->lineWidth > 0)
            return option->rect.adjusted(kInputPadX - 1, 1, -(kInputPadX - 1), -1);
        return option->rect;

    case SE_CheckBoxIndicator:
    case SE_CheckBoxContents:
    case SE_CheckBoxClickRect:
    case SE_CheckBoxFocusRect:
        if (isSwitch(w)) {
            const auto *b = qstyleoption_cast<const QStyleOptionButton *>(option);
            const QRect r = option->rect;
            const int iw = kSwitchWidth + 2 * kSwitchMargin;
            const int ih = kSwitchHeight + 2 * kSwitchMargin;
            const QRect indicator(r.right() - iw + 1, r.top() + (r.height() - ih) / 2, iw, ih);
            if (element == SE_CheckBoxIndicator || element == SE_CheckBoxFocusRect)
                return visualRect(option->direction, r, indicator);
            if (element == SE_CheckBoxContents) {
                int textWidth = 0;
                if (b) {
                    textWidth = option->fontMetrics.horizontalAdvance(b->text);
                    if (!b->icon.isNull())
                        textWidth += b->iconSize.width() + 4;
                }
                const int right = indicator.left() - kSwitchGap;
                return visualRect(option->direction, r, QRect(right - textWidth, r.top(), textWidth, r.height()));
            }
            return r;
        }
        if (element == SE_CheckBoxFocusRect)
            return option->rect;
        break;
    case SE_RadioButtonFocusRect:
        return option->rect;

    case SE_ProgressBarGroove:
    case SE_ProgressBarContents:
    case SE_ProgressBarLabel:
        if (const auto *pb = qstyleoption_cast<const QStyleOptionProgressBar *>(option)) {
            const bool horizontal = pb->state & State_Horizontal;
            const QRect r = pb->rect;
            int labelWidth = 0;
            if (pb->textVisible && horizontal)
                labelWidth = pb->fontMetrics.horizontalAdvance(u"100%"_s) + 8;
            if (element == SE_ProgressBarLabel)
                return QRect(r.right() - labelWidth + 1, r.top(), labelWidth, r.height());
            const QRect bar = r.adjusted(0, 0, -labelWidth, 0);
            const int thickness = progressThickness(w, paper());
            if (horizontal)
                return QRect(bar.left(), bar.top() + (bar.height() - thickness) / 2, bar.width(), thickness);
            return QRect(bar.left() + (bar.width() - thickness) / 2, bar.top(), thickness, bar.height());
        }
        break;

    case SE_TabBarTabLeftButton:
    case SE_TabBarTabRightButton:
        // 종이색 QTabBar 탭의 줄 방향 끝 2 px 은 탭 사이 틈 — 탭 단추(닫기 등) 자리는 그 앞 몸에서 잰다(글자는 CE_TabBarTabLabel 이 뺀다)
        if (const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option); tab && paperTabGap(w, colors(w)) > 0) {
            QStyleOptionTab body(*tab);
            body.rect = withoutTabGap(tab->rect, tab->shape, paperTabGap(w, colors(w)));
            return QProxyStyle::subElementRect(element, &body, w);
        }
        break;

    case SE_HeaderArrow:
        if (const auto *h = qstyleoption_cast<const QStyleOptionHeader *>(option)) {
            // 목업: 정렬 꺾쇠는 이름 바로 뒤 (표 머리글은 가운데 맞춤이 기본)
            return headerArrowRect(h, proxy()->pixelMetric(PM_HeaderMargin, option, w), h->rect.height());
        }
        break;
    case SE_HeaderLabel: {
        const int margin = proxy()->pixelMetric(PM_HeaderMargin, option, w);
        return option->rect.adjusted(margin, 0, -margin, 0);
    }
    case SE_ItemViewItemText:
    case SE_ItemViewItemDecoration:
    case SE_ItemViewItemCheckIndicator:
        // 시안3 연한 선택 목록: 왼쪽 3 px 지시 막대(left+2) 뒤로 내용을 띄워 글자와 붙지 않게
        if (const auto *v = qstyleoption_cast<const QStyleOptionViewItem *>(option);
            v && !qobject_cast<const QTreeView *>(w) && softSelection(w, colors(w))) {
            QStyleOptionViewItem inset(*v);
            inset.rect = v->direction == Qt::RightToLeft ? v->rect.adjusted(0, 0, -kSoftListInset, 0)
                                                         : v->rect.adjusted(kSoftListInset, 0, 0, 0);
            return QProxyStyle::subElementRect(element, &inset, w);
        }
        break;
    case SE_DockWidgetCloseButton:
    case SE_DockWidgetFloatButton:
    case SE_DockWidgetTitleBarText:
    case SE_DockWidgetIcon:
        // 오른쪽 3 px 안쪽부터 닫기 · 떼어 내기(사이 2), 글자는 왼쪽 10
        return dockTitleSubRect(element, option, w, kDockButton, 2, 3, 10);
    default:
        break;
    }
    return QProxyStyle::subElementRect(element, option, w);
}

QRect FmStyle::subControlRect(ComplexControl control, const QStyleOptionComplex *option,
                              SubControl sc, const QWidget *w) const
{
    switch (control) {
    case CC_ComboBox:
        if (const auto *cb = qstyleoption_cast<const QStyleOptionComboBox *>(option)) {
            const QRect r = cb->rect;
            QRect res;
            switch (sc) {
            case SC_ComboBoxFrame:
            case SC_ComboBoxListBoxPopup:
                res = r;
                break;
            case SC_ComboBoxArrow:
                res = QRect(r.right() - kComboArrowWidth + 1, r.top(), kComboArrowWidth, r.height());
                break;
            case SC_ComboBoxEditField:
                res = QRect(r.left() + kInputPadX, r.top() + 2, r.width() - kInputPadX - kComboArrowWidth,
                            r.height() - 4);
                break;
            default:
                return QProxyStyle::subControlRect(control, option, sc, w);
            }
            return visualRect(cb->direction, r, res);
        }
        break;

    case CC_SpinBox:
        if (const auto *sb = qstyleoption_cast<const QStyleOptionSpinBox *>(option)) {
            const QRect r = sb->rect;
            const bool buttons = sb->buttonSymbols != QAbstractSpinBox::NoButtons;
            const int half = (r.height() - 4) / 2;
            QRect res;
            switch (sc) {
            case SC_SpinBoxFrame:
                res = r;
                break;
            case SC_SpinBoxEditField:
                res = QRect(r.left() + kInputPadX, r.top() + 2,
                            r.width() - kInputPadX - (buttons ? kSpinButtonWidth + kSpinButtonInset + 1 : kInputPadX), r.height() - 4);
                break;
            case SC_SpinBoxUp:
                if (!buttons)
                    return QRect();
                res = QRect(r.right() - kSpinButtonWidth - kSpinButtonInset, r.top() + 2, kSpinButtonWidth, half);
                break;
            case SC_SpinBoxDown:
                if (!buttons)
                    return QRect();
                res = QRect(r.right() - kSpinButtonWidth - kSpinButtonInset, r.top() + 2 + half, kSpinButtonWidth,
                            r.height() - 4 - half);
                break;
            default:
                return QProxyStyle::subControlRect(control, option, sc, w);
            }
            return visualRect(sb->direction, r, res);
        }
        break;

    case CC_ScrollBar:
        if (const auto *sb = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
            // 화살표 단추 없이 홈 전체를 슬라이더가 움직인다.
            const QRect r = sb->rect;
            const bool horizontal = sb->orientation == Qt::Horizontal;
            const int length = horizontal ? r.width() : r.height();
            const qint64 range = qint64(sb->maximum) - qint64(sb->minimum);
            const int minLength = std::min(proxy()->pixelMetric(PM_ScrollBarSliderMin, sb, w), length);
            int sliderLength = length;
            if (range > 0) {
                sliderLength = int(qint64(sb->pageStep) * length / (range + sb->pageStep));
                sliderLength = std::clamp(sliderLength, minLength, length);
            }
            const int pos = sliderPositionFromValue(sb->minimum, sb->maximum, sb->sliderPosition,
                                                    length - sliderLength, sb->upsideDown);
            const auto part = [&](int start, int size) {
                return horizontal ? QRect(r.left() + start, r.top(), size, r.height())
                                  : QRect(r.left(), r.top() + start, r.width(), size);
            };
            switch (sc) {
            case SC_ScrollBarGroove:
                return r;
            case SC_ScrollBarSlider:
                return part(pos, sliderLength);
            case SC_ScrollBarSubPage:
                return part(0, pos);
            case SC_ScrollBarAddPage:
                return part(pos + sliderLength, length - pos - sliderLength);
            case SC_ScrollBarSubLine:
            case SC_ScrollBarAddLine:
            case SC_ScrollBarFirst:
            case SC_ScrollBarLast:
                return QRect();
            default:
                break;
            }
        }
        break;

    case CC_GroupBox:
        if (const auto *gb = qstyleoption_cast<const QStyleOptionGroupBox *>(option); gb && paperTitledGroup(gb, colors(w))) {
            const QRect r = gb->rect;
            const int bandHeight = std::max(kPaperCardHeader, gb->fontMetrics.height() + 4);
            switch (sc) {
            case SC_GroupBoxCheckBox:
            case SC_GroupBoxLabel: {
                // 띠 안 왼쪽 16, 세로 가운데. 굵은 15 px 제목이 들어가도록 글자 여유 16
                QStyleOptionGroupBox band = *gb;
                const int lineHeight = gb->fontMetrics.height();
                band.rect = QRect(r.left() + kPaperCardTitleX, r.top() + (bandHeight - lineHeight) / 2, r.width() - 2 * kPaperCardTitleX, lineHeight);
                return groupBoxTitleRect(&band, sc, kIndicator, 8, 16);
            }
            case SC_GroupBoxFrame:
                return r;
            case SC_GroupBoxContents:
                return r.adjusted(1, bandHeight, -1, -1);
            default:
                break;
            }
        }
        if (const auto *gb = qstyleoption_cast<const QStyleOptionGroupBox *>(option)) {
            const QRect r = gb->rect;
            const int lineHeight = gb->fontMetrics.height();
            const int titleHeight = gb->text.isEmpty() ? 0 : lineHeight + 8;
            switch (sc) {
            case SC_GroupBoxCheckBox:
            case SC_GroupBoxLabel:
                // 제목 줄(체크 + 글자)은 정렬(setAlignment)을 따른다
                return groupBoxTitleRect(gb, sc, kIndicator, 8, 8);
            case SC_GroupBoxFrame:
                return r.adjusted(0, titleHeight, 0, 0);
            case SC_GroupBoxContents:
                if (gb->features & QStyleOptionFrame::Flat)
                    return r.adjusted(0, titleHeight + 1, 0, 0);
                return r.adjusted(1, titleHeight + 1, -1, -1);
            default:
                break;
            }
        }
        break;

    case CC_Slider:
        if (const auto *sl = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
            if (const QRect res = sliderSubControlRect(sl, sc, kSliderHandle, kSliderHandle); res.isValid())
                return res;
        }
        break;

    case CC_TitleBar:
        if (const auto *tb = qstyleoption_cast<const QStyleOptionTitleBar *>(option)) {
            // 오른쪽 끝부터 닫기 · 최대화(복원) · 최소화를 틈 없이 붙인다(Windows 11). 단추는 36 × 제목 표시줄 높이,
            // 바깥 1 px 틀 선 안쪽.
            const QRect r = tb->rect;
            const Qt::WindowFlags flags = tb->titleBarFlags;
            const bool isMin = tb->titleBarState & Qt::WindowMinimized;
            const bool isMax = tb->titleBarState & Qt::WindowMaximized;
            const bool hasClose = flags & Qt::WindowSystemMenuHint;
            const bool hasMax = flags & Qt::WindowMaximizeButtonHint;
            const bool hasMin = flags & Qt::WindowMinimizeButtonHint;
            const auto at = [&](int right) {
                return QRect(right - kCaptionButtonW + 1, r.top() + 1, kCaptionButtonW, r.height() - 1);
            };
            int right = r.right() - 1;
            const QRect close = hasClose ? at(right) : QRect();
            if (hasClose)
                right = close.left() - 1;
            const bool showMax = hasMax && !isMax;
            const bool showNormal = (isMax && hasMax) || (isMin && hasMin);
            const QRect maxOrNormal = (showMax || showNormal) ? at(right) : QRect();
            if (showMax || showNormal)
                right = maxOrNormal.left() - 1;
            const bool showMin = hasMin && !isMin;
            const QRect min = showMin ? at(right) : QRect();
            const int leftmost = showMin ? min.left() : (showMax || showNormal) ? maxOrNormal.left()
                                                        : hasClose ? close.left() : r.right();
            const QRect sysMenu = (flags & Qt::WindowSystemMenuHint)
                ? QRect(r.left() + 8, r.top() + (r.height() - 16) / 2, 16, 16) : QRect();
            QRect res;
            switch (sc) {
            case SC_TitleBarCloseButton: res = close; break;
            case SC_TitleBarMaxButton: res = showMax ? maxOrNormal : QRect(); break;
            case SC_TitleBarNormalButton: res = showNormal ? maxOrNormal : QRect(); break;
            case SC_TitleBarMinButton: res = min; break;
            case SC_TitleBarSysMenu: res = sysMenu; break;
            case SC_TitleBarLabel: {
                const int left = sysMenu.isValid() ? sysMenu.right() + 8 : r.left() + 8;
                res = QRect(left, r.top(), std::max(0, leftmost - 8 - left), r.height());
                break;
            }
            case SC_TitleBarShadeButton:
            case SC_TitleBarUnshadeButton:
            case SC_TitleBarContextHelpButton:
                return QRect();
            default:
                return QProxyStyle::subControlRect(control, option, sc, w);
            }
            return visualRect(tb->direction, r, res);
        }
        break;

    default:
        break;
    }
    return QProxyStyle::subControlRect(control, option, sc, w);
}

QSize FmStyle::sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &cs,
                                const QWidget *w) const
{
    switch (type) {
    case CT_PushButton:
        if (const auto *b = qstyleoption_cast<const QStyleOptionButton *>(option)) {
            const QString keys = keyHintOf(w);
            const int chip = keys.isEmpty() ? 0 : kKeyChipGap + keyChipSize(keys).width();
            if (buttonRole(w) == ButtonRole::Link)
                return QSize(cs.width() + chip + 4, kLinkHeight);
            const bool segment = !segmentOf(w).isEmpty();
            const bool compact = isSmall(w);
            const bool dialog = density(w) == Density::Dialog;
            const int smallHeight = paper() ? (dialog ? kPaperButtonHeightSmallDialog : kPaperButtonHeightSmall)
                                            : (dialog ? kButtonHeightSmallDialog : kButtonHeightSmall);
            const int height = segment ? segmentHeight(w, paper()) : compact ? smallHeight : paper() ? kPaperButtonHeight : kButtonHeight;
            const int padX = segment ? segmentPadX(w, paper()) : compact ? kButtonPadXSmall : kButtonPadX;
            if (b->text.isEmpty() && !b->icon.isNull())
                return QSize(std::max(height, cs.width() + 16), height);
            const int minWidth = (segment || compact) ? 0 : kButtonMinWidth;
            // 세그먼트는 켜지면 굵은 글자가 되므로 여유 4 px
            // 아이콘 · 글자 간격 8(Qt가 넣어 준 4에 4를 더한다)
            const int iconGap = (!segment && !b->icon.isNull() && !b->text.isEmpty()) ? kButtonIconGap - 4 : 0;
            const int width = cs.width() + 2 * padX + (segment ? 4 : 0) + chip + iconGap;
            return QSize(std::max(minWidth, width), std::max(height, cs.height() + 8));
        }
        break;
    case CT_ToolButton: {
        const bool segment = !segmentOf(w).isEmpty();
        if (segment)
            return QSize(cs.width() + 2 * segmentPadX(w, paper()) + 4, segmentHeight(w, paper()));
        const int dropDown = toolButtonHasDropDown(option) ? kToolDropDown - 2 : 0;
        const int side = paper() ? kPaperButtonHeight : kButtonHeight;
        // 시안3 글자 도구 단추는 누름 단추와 같은 높이(글자 + 8, 최소 32 = 단추 · 입력칸 sm) — 위아래 16이면
        // 큰 글꼴에서 입력칸보다 커진다. 같은 줄의 누름 단추와는 글꼴을 키워도 높이가 같다.
        const auto *tb = qstyleoption_cast<const QStyleOptionToolButton *>(option);
        const bool hasText = tb && tb->toolButtonStyle != Qt::ToolButtonIconOnly && !tb->text.isEmpty();
        const int padY = paper() && hasText ? 8 : 16;
        return QSize(std::max(side, cs.width() + 16) + dropDown, std::max(side, cs.height() + padY));
    }

    case CT_LineEdit:
        if (const auto *f = qstyleoption_cast<const QStyleOptionFrame *>(option); f && f->lineWidth > 0)
            return QSize(cs.width() + 2 * kInputPadX, std::max(inputHeight(w, paper()), cs.height() + 2));
        return cs;
    case CT_SpinBox:
        if (const auto *sb = qstyleoption_cast<const QStyleOptionSpinBox *>(option)) {
            const bool buttons = sb->buttonSymbols != QAbstractSpinBox::NoButtons;
            return QSize(cs.width() + kInputPadX + (buttons ? kSpinButtonWidth + kSpinButtonInset + 1 : kInputPadX),
                         std::max(inputHeight(w, paper()), cs.height() + 4));
        }
        break;
    case CT_ComboBox:
        return QSize(cs.width() + kInputPadX + kComboArrowWidth + 4, std::max(inputHeight(w, paper()), cs.height() + 4));

    case CT_CheckBox:
        if (isSwitch(w)) {
            const int gap = cs.width() > 0 ? kSwitchGap : 0;
            return QSize(cs.width() + gap + kSwitchWidth + 2 * kSwitchMargin,
                         std::max(kSwitchHeight + 2 * kSwitchMargin, cs.height()));
        }
        [[fallthrough]];
    case CT_RadioButton:
        if (const QString keys = keyHintOf(w); !keys.isEmpty()) {
            QSize s = QProxyStyle::sizeFromContents(type, option, cs, w);
            s.rwidth() += kKeyChipGap + keyChipSize(keys).width();
            s.setHeight(std::max(s.height(), 20));
            return s;
        }
        break;

    case CT_TabBarTab:
        if (const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option)) {
            // 선택 탭의 굵은 글자 여유 6. 세로 탭은 가로 · 세로가 바뀐다.
            const int height = std::max(paper() ? kPaperTabHeight : kTabHeight, tab->fontMetrics.height() + 8);
            // 종이색 QTabBar 탭(파일 패널 탭 막대 포함)은 줄 방향 끝에 탭 사이 틈 2를 품는다(시안 9b .utab margin-right 2 ·
            // 파일 패널은 마지막 탭 뒤 틈 + 줄 간격 2 = 새 탭 단추까지 4).
            const int gap = paperTabGap(w, colors(w));
            if (isVerticalTab(tabSide(tab->shape)))
                return QSize(height, cs.height() + 6 + gap);
            return QSize(cs.width() + 6 + gap, height);
        }
        break;
    case CT_HeaderSection: {
        QSize s = QProxyStyle::sizeFromContents(type, option, cs, w);
        if (const auto *h = qstyleoption_cast<const QStyleOptionHeader *>(option);
            h && h->orientation == Qt::Horizontal)
            s.setHeight(std::max(paper() ? kPaperHeaderHeight : flatHeader(w) ? kHeaderHeightFlat : kHeaderHeight, h->fontMetrics.height() + 4));
        return s;
    }
    case CT_ItemViewItem: {
        QSize s = QProxyStyle::sizeFromContents(type, option, cs, w);
        s.setHeight(std::max(s.height(), paper() ? kPaperItemMinHeight : kItemMinHeight));
        if (!qobject_cast<const QTreeView *>(w) && softSelection(w, colors(w)))
            s.rwidth() += kSoftListInset;
        return s;
    }

    case CT_MenuItem:
        if (const auto *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
            if (mi->menuItemType == QStyleOptionMenuItem::Separator) {
                if (!mi->text.isEmpty())
                    return QSize(mi->fontMetrics.horizontalAdvance(mi->text) + 20, mi->fontMetrics.height() + 6);
                return QSize(cs.width(), 9);
            }
            const bool subMenu = mi->menuItemType == QStyleOptionMenuItem::SubMenu;
            // 왼쪽 6 + 체크 열 20 + 간격 8(시안3 아이콘 칸이면 판 안쪽 x40까지) + 글자 + (단축키 앞 간격) + 오른쪽 12 + (하위 메뉴 꺾쇠)
            const MenuColumns columns = menuColumns(proxy(), mi, w, colors(w));
            int width = (columns.slot ? columns.textLeft : 6 + 20 + 8) + cs.width() + 12 + (subMenu ? 12 : 0);
            if (mi->text.contains(u'\t') || mi->reservedShortcutWidth > 0)
                width += 28;
            const int custom = intProp(w, props::kMenuItemHeight);  // fm::ui::Menu::setItemHeight
            const int design = paper() ? kPaperMenuItemHeight : kMenuItemHeight;
            return QSize(width, std::max(custom > 0 ? custom : design, mi->fontMetrics.height() + 6));
        }
        break;
    case CT_MenuBarItem:
        return QSize(menuBarItemContents(qstyleoption_cast<const QStyleOptionMenuItem *>(option), cs).width() + (paper() ? 2 * kPaperMenuBarItemPadX : 20),
                     std::max(paper() ? kPaperMenuBarItemHeight : kMenuBarItemHeight, option->fontMetrics.height() + 4));

    case CT_ProgressBar:
        if (const auto *pb = qstyleoption_cast<const QStyleOptionProgressBar *>(option)) {
            if (pb->state & State_Horizontal)
                return QSize(cs.width(), pb->textVisible ? std::max(cs.height(), 16) : progressThickness(w, paper()));
            return QSize(pb->textVisible ? std::max(cs.width(), 16) : progressThickness(w, paper()), cs.height());
        }
        break;

    default:
        break;
    }
    return QProxyStyle::sizeFromContents(type, option, cs, w);
}

int FmStyle::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *w) const
{
    switch (metric) {
    case PM_MenuButtonIndicator:
        // 분할 도구 단추의 메뉴 칸만 — 메뉴 달린 누름 단추(주소 줄 드라이브 단추 등)의 폭은 그대로 둔다
        if (qstyleoption_cast<const QStyleOptionToolButton *>(option))
            return kMenuButtonIndicator;
        break;
    case PM_ButtonShiftHorizontal:
    case PM_ButtonShiftVertical:
        return 0;
    case PM_DefaultFrameWidth:
    case PM_ComboBoxFrameWidth:
    case PM_SpinBoxFrameWidth:
        return 1;
    case PM_IndicatorWidth:
    case PM_IndicatorHeight:
    case PM_ExclusiveIndicatorWidth:
    case PM_ExclusiveIndicatorHeight:
        return kIndicator;
    case PM_CheckBoxLabelSpacing:
    case PM_RadioButtonLabelSpacing:
        return 8;
    case PM_ScrollBarExtent:
        return kScrollBarExtent;
    case PM_ScrollBarSliderMin:
        return 24;
    case PM_ScrollView_ScrollBarOverlap:
    case PM_ScrollView_ScrollBarSpacing:
        return 0;
    case PM_TabBarTabHSpace:
        // 종이색 탭 좌우 여백 16(Carbon 시안 .tab · .utab padding 0 16)
        return 2 * (paper() ? 16 : kTabPadX);
    case PM_TabBarTabVSpace:
        return 8;
    case PM_TabBarBaseOverlap:
        return 1;
    case PM_TabBarTabOverlap:
        return 0;
    case PM_MenuPanelWidth:
        return 1;
    case PM_MenuHMargin:
    case PM_MenuVMargin:
        return 4;
    case PM_MenuBarPanelWidth:
        return 0;
    case PM_MenuBarItemSpacing:
        // 종이색: 항목 사이 기본 0(Editor · Viewer · Compare .row), HC 메뉴 · 도구 줄은 막대 속성으로 8(.mrow gap)
        return paper() ? intProp(w, props::kMenuBarItemSpacing) : 2;
    case PM_MenuBarHMargin:
        return paper() ? kPaperMenuBarHMargin : 6;
    case PM_MenuBarVMargin:
        // 종이색 막대는 항목 높이(32) 그대로 — 메뉴 줄 높이(Editor 32 · HC 40)는 앱이 막대를 담는 줄에서 정한다
        return paper() ? 0 : 2;
    case PM_SmallIconSize:
    case PM_ToolBarIconSize:
    case PM_ButtonIconSize:
    case PM_TabBarIconSize:
    case PM_ListViewIconSize:
        return 16;
    case PM_ToolBarItemSpacing:
        // 막대 속성으로 바꿀 수 있다. QToolBarLayout 은 스타일이 바뀔 때마다 이 값을 다시 읽으므로
        // 레이아웃에 직접 setSpacing 하면 테마 전환 뒤 2 로 돌아간다.
        return intProp(w, props::kToolBarItemSpacing, 2);
    case PM_ToolBarSeparatorExtent:
        return 13;
    case PM_ToolBarFrameWidth:
    case PM_ToolBarItemMargin:
        return 0;
    case PM_HeaderMargin:
        return 8;
    case PM_FocusFrameHMargin:
    case PM_FocusFrameVMargin:
        return 2;
    case PM_ToolTipLabelFrameWidth:
        return 5;
    case PM_SplitterWidth:
        return 5;
    case PM_TabCloseIndicatorWidth:
    case PM_TabCloseIndicatorHeight:
        return kTabClose;
    case PM_SliderThickness:
    case PM_SliderControlThickness:
    case PM_SliderLength:
        return kSliderHandle;
    case PM_TitleBarHeight:
        return kTitleBarHeight;
    case PM_TitleBarButtonSize:
        return kMdiButton;
    case PM_DockWidgetTitleMargin:
        return kDockTitleMargin;
    case PM_DockWidgetTitleBarButtonMargin:
        return kDockButtonMargin;
    case PM_DockWidgetFrameWidth:
        return 1;
    case PM_DockWidgetSeparatorExtent:
        return kDockSeparator;
    default:
        break;
    }
    return QProxyStyle::pixelMetric(metric, option, w);
}

QIcon FmStyle::standardIcon(StandardPixmap standardIcon, const QStyleOption *option, const QWidget *w) const
{
    // 관리자 권한 방패 — 목업의 두 색 방패(--shield / --shield-2). Windows 시스템 방패 대신 쓴다.
    if (standardIcon == SP_VistaShield)
        return shieldIcon(colors(w), 16);
    // 화살표 · 창 단추 · 확장 단추 등 단색 아이콘은 테마 색으로 (Fusion 그림은 검은색이라 다크에서 안 보인다).
    if (QIcon icon = themedStandardIcon(standardIcon, w, false); !icon.isNull())
        return icon;
    return QProxyStyle::standardIcon(standardIcon, option, w);
}

QPixmap FmStyle::generatedIconPixmap(QIcon::Mode iconMode, const QPixmap &pixmap, const QStyleOption *option) const
{
    // 선택한 항목의 아이콘은 그대로 — Qt 기본은 강조색을 30 % 덮어 목록 아이콘이 파랗게 물든다
    // (선택해도 글자색을 바꾸지 않는 목록 규칙과 어긋남).
    if (iconMode == QIcon::Selected)
        return pixmap;
    return QProxyStyle::generatedIconPixmap(iconMode, pixmap, option);
}

int FmStyle::styleHint(StyleHint hint, const QStyleOption *option, const QWidget *w,
                       QStyleHintReturn *returnData) const
{
    switch (hint) {
    case SH_UnderlineShortcut:
        return (m_alwaysMnemonics || m_altDown || (w && w->property("fm.showMnemonic").toBool())) ? 1 : 0;
    case SH_DialogButtonLayout:
        return QDialogButtonBox::WinLayout;
    case SH_DialogButtonBox_ButtonsHaveIcons:
        return 0;
    case SH_ItemView_ShowDecorationSelected:
        return 1;
    case SH_ItemView_ActivateItemOnSingleClick:
        return 0;
    case SH_ComboBox_Popup:
        return 0;
    case SH_ComboBox_ListMouseTracking:
    case SH_Menu_MouseTracking:
    case SH_MenuBar_MouseTracking:
    case SH_MenuBar_AltKeyNavigation:
    case SH_Menu_SupportsSections:
    case SH_Menu_Scrollable:
    case SH_ScrollBar_MiddleClickAbsolutePosition:
        return 1;
    case SH_ScrollBar_Transient:
    case SH_EtchDisabledText:
    case SH_DitherDisabledText:
        return 0;
    case SH_Table_GridLineColor:
        return static_cast<int>(colors(w)[T::Grid].rgba());
    case SH_ToolTipLabel_Opacity:
        return 255;
    case SH_TabBar_Alignment:
        return Qt::AlignLeft;
    case SH_TabBar_ElideMode:
        return Qt::ElideRight;
    case SH_LineEdit_PasswordCharacter:
        return 0x25CF;
    case SH_DockWidget_ButtonsHaveFrame:
        return 1;  // 단추 바탕을 늘 그리게(PE_PanelButtonTool) — 기호도 스타일이 그린다
    default:
        break;
    }
    return QProxyStyle::styleHint(hint, option, w, returnData);
}

} // namespace fm::style

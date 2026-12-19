#pragma once
#include <QCheckBox>
#include <QEvent>
#include <QFontMetricsF>
#include <QStringList>
#include <QStyleOptionButton>
#include <QStyleOptionFocusRect>
#include <QStylePainter>
#include <fmstyle/ThemeManager.h>
#include <algorithm>

namespace fm::ui {
// A native checkbox contract with a plain-text caption that can grow vertically.
// Retain QAbstractButton text so mnemonics and accessibility expose the full label.
// - 줄 바꿈은 낱말 경계(한국어는 어절 — 공백)에서 한다. Qt 글자 흐름 플래그로는 둘 중 하나뿐이다: TextWordWrap 은 칸보다 긴
//   낱말을 넘치게 두고, TextWrapAnywhere 는 모든 줄을 글자 단위로 끊는다(전에는 이것 때문에 어절 중간이 끊겼다). 그래서 공백에서
//   직접 줄을 나누고, 칸보다 긴 낱말이 있을 때만 TextWrapAnywhere 로 그 낱말을 자른다.
// - 상자는 첫 줄에 맞추고 글자는 위에서부터 그린다(SPEC 6a 12차 — 카드 체크박스 줄). 한 줄이면 모양 · 높이는 전과 같다.
// - 폭 상한이 없다. 너비 정책 Maximum: 한 줄 폭(sizeHint)까지만 넓어지고, 칸이 그보다 좁으면 heightForWidth 로 키가 자란다.
class WrapCheckBox final : public QCheckBox
{
public:
    explicit WrapCheckBox(QWidget* Parent = nullptr) : WrapCheckBox(QString(), Parent) {}
    explicit WrapCheckBox(const QString& Text, QWidget* Parent = nullptr) : QCheckBox(Text, Parent)
    {
        // 세로는 Preferred: Fixed 면 배치가 최대 높이를 한 줄 높이(sizeHint)로 묶어 QFormLayout 이 줄 바꿈 높이를 잘라 낸다
        QSizePolicy Policy(QSizePolicy::Maximum, QSizePolicy::Preferred, QSizePolicy::CheckBox);
        Policy.setHeightForWidth(true); setSizePolicy(Policy);
    }
    QSize sizeHint() const override
    {
        const int Width = QCheckBox::sizeHint().width();
        return QSize(Width, heightForWidth(Width));
    }
    QSize minimumSizeHint() const override
    {
        return QSize(style()->pixelMetric(QStyle::PM_IndicatorWidth, nullptr, this) + fontMetrics().averageCharWidth() * 4 + 12, firstLineBand());
    }
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int Width) const override
    {
        const int CaptionWidth = std::max(1, captionRect(Width).width());
        bool Long = false;
        const auto Lines = wrapWords(text(), QFontMetricsF(font()), CaptionWidth, &Long);
        const auto Bounds = fontMetrics().boundingRect(QRect(0, 0, CaptionWidth, 100000), captionFlags(Long), Lines);
        return std::max(firstLineBand(), Bounds.height() + 2 * captionTop());
    }
    /// 보이는 글자 — 니모닉 표시 &는 빼고 &&는 &로.
    static QString plainText(const QString& Text)
    {
        QString Result; Result.reserve(Text.size());
        for (qsizetype I = 0; I < Text.size(); ++I) {
            if (Text[I] != QLatin1Char('&')) { Result += Text[I]; continue; }
            if (I + 1 < Text.size() && Text[I + 1] == QLatin1Char('&')) { Result += QLatin1Char('&'); ++I; }
        }
        return Result;
    }
    /// 공백(어절) 경계에서 Width 안에 들어가게 줄을 나눈 글자('\n'). 니모닉 &는 폭에 넣지 않는다.
    /// Overflow: 칸보다 긴 낱말이 있었는가(그 낱말은 그릴 때 글자 단위로 자른다).
    static QString wrapWords(const QString& Text, const QFontMetricsF& Metrics, qreal Width, bool* Overflow = nullptr)
    {
        bool Long = false; QStringList Lines;
        const auto Fits = [&](const QString& Line) { return Metrics.horizontalAdvance(plainText(Line)) <= Width; };
        for (const auto& Paragraph : Text.split(QLatin1Char('\n'))) {
            QString Line; bool First = true;
            for (const auto& Word : Paragraph.split(QLatin1Char(' '))) {
                if (First) { Line = Word; First = false; }
                else if (Fits(Line + QLatin1Char(' ') + Word)) Line += QLatin1Char(' ') + Word;
                else { Lines.append(Line); Line = Word; }
                if (!Fits(Line)) Long = true;
            }
            Lines.append(Line);
        }
        if (Overflow) *Overflow = Long;
        return Lines.join(QLatin1Char('\n'));
    }
protected:
    void paintEvent(QPaintEvent*) override
    {
        QStylePainter Painter(this); QStyleOptionButton Option; initStyleOption(&Option);
        const bool Focus = Option.state.testFlag(QStyle::State_HasFocus);
        // 상자는 첫 줄 띠(한 줄 높이)의 가운데 — 글자가 몇 줄이든 첫 줄 옆에 남는다
        Option.text.clear(); Option.state &= ~QStyle::State_HasFocus; Option.rect = QRect(0, 0, width(), firstLineBand());
        Painter.drawControl(QStyle::CE_CheckBox, Option);
        const auto Caption = captionRect(width());
        bool Long = false;
        const auto Lines = wrapWords(text(), QFontMetricsF(font()), Caption.width(), &Long);
        style()->drawItemText(&Painter, Caption, captionFlags(Long), Option.palette, isEnabled(), Lines, QPalette::WindowText);
        if (Focus) {
            QStyleOptionFocusRect Frame; Frame.initFrom(this); Frame.rect = rect().adjusted(1, 1, -1, -1);
            Frame.backgroundColor = palette().color(QPalette::Window); Painter.drawPrimitive(QStyle::PE_FrameFocusRect, Frame);
        }
    }
    bool hitButton(const QPoint& Point) const override { return rect().contains(Point); }
    void changeEvent(QEvent* Event) override
    {
        QCheckBox::changeEvent(Event);
        if (Event->type() == QEvent::FontChange || Event->type() == QEvent::StyleChange) updateGeometry();
    }
private:
    // 한 줄일 때의 높이 — 상자는 이 띠의 가운데에 선다. 글자 높이 + 위아래 4, 종이색은 컨트롤 높이 sm 32 와 같은
    // 글자 높이 + 위아래 6(Carbon 시안 .srow 최소 32 — 15 px 글꼴에서 32).
    int firstLineBand() const
    {
        const int Pad = fm::style::themeColorsFor(this).isPaperFluent() ? 12 : 8;
        return std::max(QCheckBox::sizeHint().height(), fontMetrics().height() + Pad);
    }
    int captionTop() const { return (firstLineBand() - fontMetrics().height()) / 2; }
    // 글자 칸: 가로는 스타일의 SE_CheckBoxContents(상자 + 간격 뒤, 오른쪽에서 왼쪽이면 뒤집힘), 세로는 첫 줄 위 여백부터.
    QRect captionRect(int Width) const
    {
        QStyleOptionButton Option; initStyleOption(&Option); Option.rect = QRect(0, 0, Width, firstLineBand());
        const auto Contents = style()->subElementRect(QStyle::SE_CheckBoxContents, &Option, this);
        return QRect(Contents.x(), captionTop(), Contents.width(), std::max(0, height() - 2 * captionTop()));
    }
    int captionFlags(bool Long) const
    {
        int Flags = QStyle::visualAlignment(layoutDirection(), Qt::AlignLeft | Qt::AlignTop) | Qt::TextWordWrap;
        if (Long) Flags |= Qt::TextWrapAnywhere;
        Flags |= style()->styleHint(QStyle::SH_UnderlineShortcut, nullptr, this) ? Qt::TextShowMnemonic : Qt::TextHideMnemonic;
        return Flags;
    }
};
} // namespace fm::ui

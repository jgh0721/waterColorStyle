#pragma once

// 카드 · 폼 정렬(SPEC 6a 12차, 결정 3 — "카드형 체크박스: 입력 칸 열로 통일").
// 레이블 | 칸 줄이 있는 카드(QFormLayout)에서 체크박스 줄과 그 아래 도움말은 빈 레이블 + 칸 열에 두어 상자의 x 가
// 입력 칸의 x 와 같게 한다. 긴 글자는 칸 안에서 어절 단위로 줄을 바꾸고 상자는 첫 줄에 선다(WrapCheckBox).
// 스위치 줄 · 체크박스만 있는 카드는 이 도우미를 쓰지 않는다(카드 왼쪽에서 시작).
//   setupCardForm  카드 여백 16 · 레이블 열 최소 160(좁은 카드 128) · 레이블-칸 간격 16(도구 창 8) · 줄 간격 8
//                  CardLabelColumn::Fixed 면 레이블 열을 그 폭으로 고정하고 긴 레이블은 어절 단위로 줄을 바꾼다(시안 .fr 160px)
//   addFieldRow    빈 레이블 + 칸 열(체크박스 · 도움말 · 단추 줄)
//   addCheckRow    WrapCheckBox 를 만들어 칸 열에 넣는다
//   CheckWithTrailing  체크박스 + 오른쪽 끝 칸(스핀 상자 등) 한 줄 — 체크박스는 남는 폭에서 줄을 바꾼다
//   CardColumns    카드 여러 열(시안 grid repeat(2, minmax(0, 1fr)) · 간격 16) — 열 폭을 같게 나누고 카드를 위에서부터 쌓는다
#include <fmwidgets/WrapCheckBox.h>

#include <QComboBox>
#include <QEvent>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QList>
#include <QPointer>
#include <QStyle>
#include <QVBoxLayout>

#include <algorithm>

namespace fm::ui {

namespace cardform {
inline constexpr int kLabelWidth = 160;       // 레이블 열(기본)
inline constexpr int kNarrowLabelWidth = 128; // 좁은 카드(테마 색상 · 다중 이름 변경 규칙 카드)
inline constexpr int kColumnGap = 16;         // 레이블 ↔ 칸
inline constexpr int kToolColumnGap = 8;      // 도구 창(파일에서 찾기 등)의 레이블 ↔ 칸
inline constexpr int kMargin = 16;            // 카드 안 여백
inline constexpr int kRowGap = 8;             // 줄 간격
inline constexpr int kCardGap = 16;           // 카드 사이 · 카드 열 사이
} // namespace cardform

/// 레이블 열: AtLeast = 최소 폭(긴 레이블은 그 카드의 열을 넓힌다), Fixed = 고정 폭(긴 레이블은 어절 단위로 줄을 바꾸고 칸은
/// 그 줄의 가운데에 선다 — 시안 .fr 의 align-items: center).
enum class CardLabelColumn { AtLeast, Fixed };

namespace detail {
// QFormLayout 은 레이블 열 폭을 가장 넓은 레이블로 정하고 고정 폭을 둘 수 없다 — 레이블마다 최소(또는 고정) 폭을 건다.
// 행은 만든 뒤에도 붙으므로(addRow(QString, …)가 레이블을 만든다) 배치를 다시 잡을 때마다 새 레이블에 건다.
// AtLeast: 레이블이 최소 폭보다 길면 열이 그만큼 넓어진다(한 카드 안의 칸 열은 여전히 한 줄로 맞는다).
// Fixed: QLabel 은 줄 바꿈을 켠다 — Qt 는 한글을 공백에서 나눈다(QTextEngine 의 HangulLineBreakTailoring).
class CardFormLabels final : public QObject
{
public:
    CardFormLabels(QFormLayout *form, int width, CardLabelColumn column, QWidget *host)
        : QObject(host), m_form(form), m_width(width), m_column(column)
    {
        host->installEventFilter(this);
        apply();
    }
    void apply() const
    {
        if (!m_form)
            return;
        const bool fixed = m_column == CardLabelColumn::Fixed;
        bool changed = false;
        for (int row = 0; row < m_form->rowCount(); ++row) {
            auto *item = m_form->itemAt(row, QFormLayout::LabelRole);
            auto *label = item ? item->widget() : nullptr;
            if (!label)
                continue;
            if (!fixed) {
                if (label->minimumWidth() < m_width)
                    label->setMinimumWidth(m_width);
                continue;
            }
            if (auto *text = qobject_cast<QLabel *>(label); text && !text->wordWrap())
                text->setWordWrap(true);
            if (label->minimumWidth() != m_width || label->maximumWidth() != m_width)
                label->setFixedWidth(m_width);
            auto *field = m_form->itemAt(row, QFormLayout::FieldRole);
            if (!field || !field->widget())
                continue;
            // 두 줄 레이블 옆의 칸은 줄의 가운데에(QFormLayout 은 칸을 줄 위쪽에 붙인다)
            if (!(field->alignment() & Qt::AlignVertical_Mask)) {
                field->setAlignment(field->alignment() | Qt::AlignVCenter);
                changed = true;
            }
            // 반 폭 카드: 긴 항목의 콤보가 칸 열(곧 카드 열)의 최소 폭을 밀어내지 않게 — 좁으면 줄여 그린다(시안 '사이클 기반(…Proces…')
            if (auto *combo = qobject_cast<QComboBox *>(field->widget());
                combo && combo->sizeAdjustPolicy() != QComboBox::AdjustToMinimumContentsLengthWithIcon) {
                combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
                if (combo->minimumContentsLength() == 0)
                    combo->setMinimumContentsLength(10);
            }
        }
        if (changed)
            m_form->invalidate();
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::LayoutRequest || event->type() == QEvent::Polish)
            apply();
        return QObject::eventFilter(watched, event);
    }

private:
    QPointer<QFormLayout> m_form;
    int m_width;
    CardLabelColumn m_column;
};

// 칸 열 줄의 빈 레이블 자리. QFormLayout 은 레이블이 없는 칸 줄의 높이를 칸의 heightForWidth 와 높이 맞춤 전 sizeHint 중
// 큰 값으로 잡는다(QFormLayoutPrivate::setupHfwLayoutData — 레이블이 있을 때만 앞 값을 지운다). 줄 바꿈 QLabel 은 sizeHint 가
// 황금비 폭 기준 여러 줄이라 칸 열에 두면 위아래가 빈다 — 높이 0 인 자리를 레이블로 두어 줄 높이가 heightForWidth 를 따르게 한다.
// 칸을 숨기거나 보이면 자리도 따라간다(숨긴 줄이 간격만 남기지 않게).
class FieldRowSpacer final : public QWidget
{
public:
    FieldRowSpacer(QWidget *field, QWidget *parent) : QWidget(parent)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);
        setFixedHeight(0);
        if (field->isHidden())
            hide();  // 보이기는 레이아웃이 부모에 붙일 때 맡긴다(부모 없는 위젯에 show 를 부르면 창이 뜬다)
        field->installEventFilter(this);
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::ShowToParent || event->type() == QEvent::HideToParent)
            setVisible(event->type() == QEvent::ShowToParent);
        return QWidget::eventFilter(watched, event);
    }
};

// 카드 한 열. 기준 폭을 내용의 최소 폭으로 알려, 열들이 기준 폭이 아니라 늘이기 비율(같음)로 폭을 나누게 한다
// (기준 폭이 몫보다 큰 열은 몫 대신 기준 폭을 받아 열 폭이 달라진다 — qGeomCalc).
class CardColumn final : public QWidget
{
public:
    using QWidget::QWidget;
    QSize sizeHint() const override { return {minimumSizeHint().width(), QWidget::sizeHint().height()}; }
};
} // namespace detail

/// 카드 폼의 여백 · 간격 · 레이블 열 최소 폭. 폼은 부모 위젯(카드)에 붙은 뒤 부른다.
inline void setupCardForm(QFormLayout *form, int labelWidth = cardform::kLabelWidth, int columnGap = cardform::kColumnGap,
                          int margin = cardform::kMargin, CardLabelColumn column = CardLabelColumn::AtLeast)
{
    form->setContentsMargins(margin, margin, margin, margin);
    form->setHorizontalSpacing(columnGap);
    form->setVerticalSpacing(cardform::kRowGap);
    if (auto *host = form->parentWidget())
        new detail::CardFormLabels(form, labelWidth, column, host);
}
/// 레이블 열을 고정 폭으로(긴 레이블은 어절 단위로 줄 바꿈) — 카드 열(CardColumns) 안의 좁은 카드.
inline void setupFixedCardForm(QFormLayout *form, int labelWidth = cardform::kLabelWidth)
{
    setupCardForm(form, labelWidth, cardform::kColumnGap, cardform::kMargin, CardLabelColumn::Fixed);
}

/// 빈 레이블 + 칸 열 — 체크박스 · 칸에 딸린 도움말 · 폼 동작 단추 줄.
inline void addFieldRow(QFormLayout *form, QWidget *field)
{
    form->addRow(new detail::FieldRowSpacer(field, form->parentWidget()), field);
}
inline void addFieldRow(QFormLayout *form, QLayout *field) { form->addRow(static_cast<QWidget *>(nullptr), field); }

/// 줄 바꿈 체크박스를 만들어 칸 열에 넣는다.
inline WrapCheckBox *addCheckRow(QFormLayout *form, const QString &text, QWidget *parent = nullptr)
{
    auto *check = new WrapCheckBox(text, parent ? parent : form->parentWidget());
    addFieldRow(form, check);
    return check;
}

/// 체크박스 + 오른쪽 끝 칸 한 줄(시안 '창이 있으면 먼저 닫기를 요청 [5 초]'). 칸은 제 크기로 오른쪽 끝 · 세로 가운데,
/// 체크박스는 남는 폭(한 줄 폭까지)에서 줄을 바꾼다. 줄 높이는 그 폭의 heightForWidth 로 직접 계산한다 — QHBoxLayout 에 넣으면
/// QFormLayout 칸 줄의 높이가 한 줄 기준으로 잡혀 둘째 줄이 잘린다.
class CheckWithTrailing final : public QWidget
{
public:
    CheckWithTrailing(WrapCheckBox *check, QWidget *trailing, QWidget *parent = nullptr)
        : QWidget(parent), m_check(check), m_trailing(trailing)
    {
        check->setParent(this);
        trailing->setParent(this);
        QSizePolicy policy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        policy.setHeightForWidth(true);
        setSizePolicy(policy);
    }
    QSize sizeHint() const override
    {
        const QSize c = m_check->sizeHint(), t = m_trailing->sizeHint();
        return {c.width() + kGap + t.width(), std::max(c.height(), t.height())};
    }
    QSize minimumSizeHint() const override
    {
        const QSize c = m_check->minimumSizeHint(), t = m_trailing->sizeHint();
        return {c.width() + kGap + t.width(), std::max(c.height(), t.height())};
    }
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override
    {
        return std::max(m_trailing->sizeHint().height(), m_check->heightForWidth(checkWidth(width)));
    }

protected:
    void resizeEvent(QResizeEvent *) override { place(); }
    bool event(QEvent *event) override
    {
        if (event->type() == QEvent::LayoutRequest) {  // 글꼴 · 글자가 바뀌어 자식 크기가 달라졌다
            updateGeometry();
            place();
        }
        return QWidget::event(event);
    }

private:
    static constexpr int kGap = 8;
    int checkWidth(int width) const
    {
        return std::max(m_check->minimumSizeHint().width(),
                        std::min(m_check->sizeHint().width(), width - kGap - m_trailing->sizeHint().width()));
    }
    void place()
    {
        const QSize t = m_trailing->sizeHint();
        const int w = checkWidth(width()), h = m_check->heightForWidth(w);
        m_check->setGeometry(QStyle::visualRect(layoutDirection(), rect(), QRect(0, (height() - h) / 2, w, h)));
        m_trailing->setGeometry(QStyle::visualRect(layoutDirection(), rect(), QRect(width() - t.width(), (height() - t.height()) / 2, t.width(), t.height())));
    }

    WrapCheckBox *m_check;
    QWidget *m_trailing;
};

/// 카드 여러 열. 열 폭은 같게 나누고(내용의 최소 폭 아래로는 줄이지 않는다 — 그보다 좁으면 바깥 스크롤 영역이 스크롤한다),
/// 카드는 열마다 위에서부터 16 간격으로 쌓는다.
class CardColumns final : public QWidget
{
public:
    explicit CardColumns(int columns = 2, QWidget *parent = nullptr) : QWidget(parent)
    {
        auto *row = new QHBoxLayout(this);
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(cardform::kCardGap);
        for (int index = 0; index < columns; ++index) {
            auto *column = new detail::CardColumn(this);
            auto *stack = new QVBoxLayout(column);
            stack->setContentsMargins(0, 0, 0, 0);
            stack->setSpacing(cardform::kCardGap);
            stack->addStretch(1);
            row->addWidget(column, 1);
            m_columns.append(column);
        }
    }
    /// 열(0부터)의 맨 아래에 카드를 붙인다.
    void addCard(int column, QWidget *card)
    {
        auto *stack = static_cast<QVBoxLayout *>(m_columns.at(column)->layout());
        stack->insertWidget(stack->count() - 1, card);
    }
    QWidget *column(int index) const { return m_columns.at(index); }

private:
    QList<QWidget *> m_columns;
};

} // namespace fm::ui

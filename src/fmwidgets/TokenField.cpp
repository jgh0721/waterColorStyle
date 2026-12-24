#include "fmwidgets/TokenField.h"

#include <fmstyle/Glyphs.h>
#include <fmstyle/StylePaint.h>
#include <fmstyle/ThemeManager.h>

#include <QHelpEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QRegularExpression>
#include <QStyleOptionFrame>
#include <QToolTip>

#include <algorithm>

namespace fm::ui {

namespace fs = fm::style;
using T = fs::Token;

namespace {

constexpr int kPad = 8;       // 칸 안쪽 좌우
constexpr int kGap = 4;       // 조각 사이
constexpr int kChip = 24;     // 조각 높이
constexpr int kClose = 20;    // × 를 누르는 자리의 폭
constexpr int kMinEditor = 48;

QFont chipFont(const QWidget *widget)
{
    return fs::pixelFont(widget->font(), 13);
}

} // namespace

TokenField::TokenField(QWidget *parent)
    : QWidget(parent), m_editor(new QLineEdit(this))
{
    // 바탕은 이 위젯이 입력 칸과 같은 틀로 그린다.
    m_editor->setFrame(false);
    m_editor->setAttribute(Qt::WA_MacShowFocusRect, false);
    m_editor->setTextMargins(0, 0, 0, 0);
    m_editor->installEventFilter(this);
    setFocusProxy(m_editor);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setCursor(Qt::IBeamCursor);
    auto policy = QSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
    connect(m_editor, &QLineEdit::textEdited, this, [this](const QString &text) {
        m_selected = -1;
        if (text.contains(QLatin1Char(',')) || text.contains(QLatin1Char(';')) || text.contains(QLatin1Char('\n')))
            commitText();
        update();
    });
    connect(&fs::ThemeManager::instance(), &fs::ThemeManager::changed, this, [this] { update(); });
    connect(&fs::ThemeManager::instance(), &fs::ThemeManager::fontsChanged, this, [this] { refresh(); });
}

void TokenField::setTokens(const QStringList &tokens)
{
    if (tokens == m_tokens)
        return;
    m_tokens = tokens;
    m_selected = m_hover = -1;
    refresh();
}

void TokenField::setPlaceholderText(const QString &text)
{
    m_placeholder = text;
    m_editor->setPlaceholderText(m_tokens.isEmpty() ? m_placeholder : QString());
}

bool TokenField::commitText()
{
    static const QRegularExpression separators(QStringLiteral("[,;\\r\\n]"));
    const auto before = m_tokens;
    for (const auto &part : m_editor->text().split(separators))
        add(part);
    m_editor->clear();
    if (m_tokens == before)
        return false;
    refresh();
    Q_EMIT tokensEdited(m_tokens);
    return true;
}

void TokenField::add(const QString &text)
{
    const auto token = text.simplified();
    if (!token.isEmpty() && !m_tokens.contains(token, Qt::CaseInsensitive))
        m_tokens.append(token);
}

void TokenField::remove(int index)
{
    if (index < 0 || index >= m_tokens.size() || !isEnabled())
        return;
    m_tokens.removeAt(index);
    m_selected = m_hover = -1;
    refresh();
    Q_EMIT tokensEdited(m_tokens);
}

void TokenField::refresh()
{
    m_editor->setFont(font());
    m_editor->setPlaceholderText(m_tokens.isEmpty() ? m_placeholder : QString());
    m_editor->setAccessibleDescription(m_tokens.join(QStringLiteral(", ")));
    arrange();
    updateGeometry();
    update();
}

TokenField::Placement TokenField::place(int width) const
{
    Placement out;
    const QFontMetrics metrics(chipFont(this));
    const int chipHeight = std::max(kChip, metrics.height() + 6);
    // 입력 칸의 권장 높이에는 테두리 여백이 들어 있다. 한 줄이면 다른 칸과 같은 32가 된다.
    const int row = std::max(chipHeight, QFontMetrics(font()).height() + 2);
    const int right = std::max(width - kPad, kPad + kMinEditor);
    int x = kPad, y = 4;
    for (const auto &token : m_tokens) {
        const int wanted = 8 + metrics.horizontalAdvance(token) + kClose;
        const int chip = std::min(wanted, right - kPad);
        if (x > kPad && x + chip > right) {
            x = kPad;
            y += row + kGap;
        }
        out.chips.append({x, y + (row - chipHeight) / 2, chip, chipHeight});
        x += chip + kGap;
    }
    if (x > kPad && right - x < kMinEditor) {
        x = kPad;
        y += row + kGap;
    }
    // 조각이 없으면 다른 입력 칸과 글자 시작 자리를 맞춘다.
    const int inset = m_tokens.isEmpty() ? 8 : 0;
    out.editor = {x + inset, y, std::max(right - x - inset, kMinEditor), row};
    out.height = std::max(32, y + row + 4);
    return out;
}

void TokenField::arrange()
{
    const auto now = place(width());
    m_chips = now.chips;
    // 한 줄이면 칸의 가운데에 놓는다.
    const int shift = now.height < height() ? (height() - now.height) / 2 : 0;
    for (auto &chip : m_chips)
        chip.translate(0, shift);
    m_editor->setGeometry(now.editor.translated(0, shift));
}

QSize TokenField::sizeHint() const
{
    return {220, place(std::max(width(), 160)).height};
}

QSize TokenField::minimumSizeHint() const
{
    return {120, place(std::max(width(), 160)).height};
}

int TokenField::heightForWidth(int width) const
{
    return place(width).height;
}

QRect TokenField::closeRect(const QRect &chip) const
{
    return {chip.right() - kClose + 1, chip.top(), kClose, chip.height()};
}

int TokenField::closeAt(const QPoint &pos) const
{
    for (int i = 0; i < m_chips.size(); ++i)
        if (closeRect(m_chips.at(i)).contains(pos))
            return i;
    return -1;
}

void TokenField::paintEvent(QPaintEvent *)
{
    const auto &tc = fs::themeColorsFor(this);
    QPainter p(this);
    QStyleOptionFrame frame;
    frame.initFrom(this);
    frame.lineWidth = 1;
    frame.state |= QStyle::State_Sunken;
    if (m_editor->hasFocus())
        frame.state |= QStyle::State_HasFocus;
    style()->drawPrimitive(QStyle::PE_PanelLineEdit, &frame, &p, this);

    p.setRenderHint(QPainter::Antialiasing);
    const auto text = chipFont(this);
    p.setFont(text);
    const QFontMetrics metrics(text);
    const qreal radius = fs::squareCorners(tc) ? 0 : 6;
    for (int i = 0; i < m_chips.size(); ++i) {
        const auto &chip = m_chips.at(i);
        const bool selected = i == m_selected;
        p.setPen(Qt::NoPen);
        p.setBrush(selected ? tc[T::Accent] : tc[T::Head]);
        p.drawRoundedRect(chip, radius, radius);
        p.setPen(selected ? tc[T::OnAccent] : isEnabled() ? tc[T::Fg] : tc[T::Fg3]);
        const QRect label = chip.adjusted(8, 0, -kClose, 0);
        p.drawText(label, Qt::AlignLeft | Qt::AlignVCenter, metrics.elidedText(m_tokens.at(i), Qt::ElideRight, label.width()));
        const auto close = closeRect(chip);
        if (i == m_hover) {
            p.setPen(Qt::NoPen);
            p.setBrush(tc[T::Line]);
            p.drawRoundedRect(QRectF(close.center().x() - 7, close.center().y() - 7, 16, 16), radius ? 4 : 0, radius ? 4 : 0);
        }
        fs::paintGlyph(&p, fs::Glyph::Close, QRectF(close.center().x() - 5, close.center().y() - 5, 12, 12),
                       selected ? tc[T::OnAccent] : tc[T::Fg2]);
    }
}

void TokenField::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    arrange();
}

void TokenField::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange || event->type() == QEvent::EnabledChange)
        refresh();
}

void TokenField::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        if (const int at = closeAt(event->position().toPoint()); at >= 0)
            remove(at);
        else
            m_editor->setFocus(Qt::MouseFocusReason);
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void TokenField::mouseMoveEvent(QMouseEvent *event)
{
    const int at = closeAt(event->position().toPoint());
    if (at != m_hover) {
        m_hover = at;
        setCursor(at < 0 ? Qt::IBeamCursor : Qt::ArrowCursor);
        update();
    }
    QWidget::mouseMoveEvent(event);
}

void TokenField::leaveEvent(QEvent *event)
{
    m_hover = -1;
    update();
    QWidget::leaveEvent(event);
}

bool TokenField::event(QEvent *event)
{
    if (event->type() == QEvent::ToolTip) {
        const auto pos = static_cast<QHelpEvent *>(event)->pos();
        for (int i = 0; i < m_chips.size(); ++i) {
            if (!m_chips.at(i).contains(pos))
                continue;
            QToolTip::showText(mapToGlobal(pos), closeRect(m_chips.at(i)).contains(pos) ? tr("%1 빼기").arg(m_tokens.at(i)) : m_tokens.at(i), this);
            return true;
        }
    }
    return QWidget::event(event);
}

bool TokenField::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != m_editor)
        return QWidget::eventFilter(watched, event);
    switch (event->type()) {
    case QEvent::FocusIn:
        update();
        break;
    case QEvent::FocusOut:
        m_selected = -1;
        // 오른쪽 단추 메뉴를 연 동안에는 쓰던 글자를 그대로 둔다.
        if (static_cast<QFocusEvent *>(event)->reason() != Qt::PopupFocusReason)
            commitText();
        update();
        break;
    case QEvent::KeyPress: {
        const auto *key = static_cast<QKeyEvent *>(event);
        const bool atStart = m_editor->cursorPosition() == 0 && !m_editor->hasSelectedText();
        if ((key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter) && !m_editor->text().trimmed().isEmpty()
            && !(key->modifiers() & (Qt::ControlModifier | Qt::AltModifier))) {
            commitText();
            return true;
        }
        if ((key->key() == Qt::Key_Backspace || key->key() == Qt::Key_Delete) && m_selected >= 0) {
            remove(m_selected);
            return true;
        }
        if (key->key() == Qt::Key_Backspace && atStart && !m_tokens.isEmpty()) {
            m_selected = int(m_tokens.size()) - 1;
            update();
            return true;
        }
        if (key->key() == Qt::Key_Left && (m_selected > 0 || (m_selected < 0 && atStart && !m_tokens.isEmpty()))) {
            m_selected = m_selected < 0 ? int(m_tokens.size()) - 1 : m_selected - 1;
            update();
            return true;
        }
        if (key->key() == Qt::Key_Right && m_selected >= 0) {
            m_selected = m_selected + 1 < m_tokens.size() ? m_selected + 1 : -1;
            update();
            return true;
        }
        if (key->key() == Qt::Key_Escape && m_selected >= 0) {
            m_selected = -1;
            update();
            return true;
        }
        break;
    }
    default:
        break;
    }
    return QWidget::eventFilter(watched, event);
}

} // namespace fm::ui

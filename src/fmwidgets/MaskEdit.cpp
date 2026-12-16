#include "fmwidgets/MaskEdit.h"

#include <fmstyle/ThemeManager.h>

#include <QCoreApplication>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QListWidget>
#include <QScreen>
#include <QTextCharFormat>
#include <QTimer>

namespace fm::ui {

MaskEdit::MaskEdit(QWidget *parent)
    : QLineEdit(parent)
{
    // 목록은 입력 칸의 포커스를 가져가지 않는다: 키는 칸이 받고 목록은 그리기만 한다.
    m_popup = new QListWidget(this);
    m_popup->setWindowFlags(Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
    m_popup->setAttribute(Qt::WA_ShowWithoutActivating);
    m_popup->setFocusPolicy(Qt::NoFocus);
    m_popup->setUniformItemSizes(true);
    m_popup->setObjectName(QStringLiteral("fm.maskEdit.completion"));
    m_popup->hide();
    connect(m_popup, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        m_popup->setCurrentItem(item);
        acceptCompletion();
    });
    connect(this, &QLineEdit::textChanged, this, [this] {
        scheduleFormats();
        if (m_activeOpen >= 0)
            updateCompletion();
    });
    connect(this, &QLineEdit::cursorPositionChanged, this, [this] {
        if (m_activeOpen >= 0)
            updateCompletion();
        Q_EMIT hintChanged();
    });
    connect(&fm::style::ThemeManager::instance(), &fm::style::ThemeManager::changed, this, &MaskEdit::scheduleFormats);
}

void MaskEdit::setSpans(const QList<Span> &spans)
{
    m_spans = spans;
    scheduleFormats();
}

void MaskEdit::setCompletions(const QList<Completion> &items)
{
    m_completions = items;
    if (m_completions.isEmpty())
        closeCompletion();
}

void MaskEdit::setRecent(const QStringList &recent)
{
    m_recent = recent;
    m_recentAt = -1;
}

void MaskEdit::scheduleFormats()
{
    if (m_formatsPending)
        return;
    m_formatsPending = true;
    QTimer::singleShot(0, this, &MaskEdit::applyFormats);
}

void MaskEdit::applyFormats()
{
    m_formatsPending = false;
    // 서식 이벤트는 빈 조합 문자열을 함께 보낸다. 조합 중에 보내면 쓰던 한글 음절이 사라진다.
    if (m_composing)
        return;
    QList<QInputMethodEvent::Attribute> attributes;
    const int cursor = cursorPosition();
    const int size = int(text().size());
    for (const auto &span : std::as_const(m_spans)) {
        if (span.tone == RenameTone::Plain || span.begin < 0 || span.begin >= size)
            continue;
        QTextCharFormat format;
        const QColor color = renameToneColor(span.tone);
        format.setForeground(color);
        const auto fill = property("fm.tokenBackground").value<QColor>();
        if (fill.isValid() && span.tone != RenameTone::Error) format.setBackground(fill);
        if (span.tone == RenameTone::Error) {
            format.setUnderlineStyle(QTextCharFormat::WaveUnderline);
            format.setUnderlineColor(color);
        }
        attributes.append({QInputMethodEvent::TextFormat, span.begin - cursor, qMin(span.length, size - span.begin), format});
    }
    QInputMethodEvent event(QString(), attributes);
    m_applying = true;
    QCoreApplication::sendEvent(this, &event);
    m_applying = false;
}

void MaskEdit::inputMethodEvent(QInputMethodEvent *event)
{
    QLineEdit::inputMethodEvent(event);
    if (m_applying)
        return;
    m_composing = !event->preeditString().isEmpty();
    if (!m_composing)
        scheduleFormats();
}

void MaskEdit::changeEvent(QEvent *event)
{
    QLineEdit::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange || event->type() == QEvent::FontChange)
        scheduleFormats();
}

void MaskEdit::applyFix(int begin, int end, const QString &replacement)
{
    const int size = int(text().size());
    const int from = qBound(0, begin, size);
    const int to = qBound(from, end, size);
    setSelection(from, to - from);
    insert(replacement);
    setFocus(Qt::OtherFocusReason);
}

void MaskEdit::replaceAll(const QString &value)
{
    if (value == text())
        return;
    selectAll();
    insert(value);
}

int MaskEdit::openBracket() const
{
    // 커서 앞의 짝 없는 '[' — 그 뒤가 아직 평범한 토큰 본문일 때만(함수 인수 목록 안은 아님). "[["는 글자다.
    const QString value = text();
    for (int i = cursorPosition() - 1; i >= 0; --i) {
        const QChar c = value.at(i);
        if (c == u']' || c == u'(' || c == u')' || c == u',' || c == u'"' || c == u' ')
            return -1;
        if (c == u'[') {
            int run = 0;
            for (int j = i; j >= 0 && value.at(j) == u'['; --j)
                ++run;
            return run % 2 ? i : -1;
        }
    }
    return -1;
}

void MaskEdit::insertToken(const QString &body, bool raw)
{
    closeCompletion();
    if (!raw) {
        if (const int open = openBracket(); open >= 0) {
            int end = cursorPosition();
            if (end < text().size() && text().at(end) == u']')
                ++end;
            setSelection(open, end - open);
        }
    }
    insert(raw ? body : u'[' + body + u']');
    setFocus(Qt::OtherFocusReason);
}

bool MaskEdit::isCompletionVisible() const
{
    return m_popup->isVisible();
}

void MaskEdit::openCompletion()
{
    if (m_completions.isEmpty())
        return;
    int open = openBracket();
    if (open < 0) {
        insert(QStringLiteral("["));
        open = cursorPosition() - 1;
    }
    m_activeOpen = open;
    updateCompletion();
}

void MaskEdit::closeCompletion()
{
    m_activeOpen = -1;
    m_popup->hide();
}

void MaskEdit::updateCompletion()
{
    const int open = openBracket();
    if (open < 0 || open != m_activeOpen || m_completions.isEmpty() || !hasFocus()) {
        closeCompletion();
        return;
    }
    // 앞부분이 맞는 것 → 설명 · 본문에 들어 있는 것 순으로 8개까지. 대소문자만 다른 후보도 넣는다.
    const QString prefix = text().mid(open + 1, cursorPosition() - open - 1);
    QList<Completion> starts, contains;
    for (const auto &item : std::as_const(m_completions)) {
        if (item.body.startsWith(prefix, Qt::CaseInsensitive))
            starts.append(item);
        else if (item.label.contains(prefix, Qt::CaseInsensitive) || item.body.contains(prefix, Qt::CaseInsensitive))
            contains.append(item);
    }
    auto items = starts + contains;
    if (items.size() > 8)
        items.resize(8);
    m_popup->clear();
    if (items.isEmpty()) {
        m_popup->hide();
        return;
    }
    for (const auto &item : std::as_const(items)) {
        auto *row = new QListWidgetItem(QStringLiteral("[%1]   %2").arg(item.body, item.label), m_popup);
        row->setData(Qt::UserRole, item.body);
        row->setToolTip(item.group);
    }
    m_popup->setCurrentRow(0);
    const int width = qMax(280, m_popup->sizeHintForColumn(0) + 28);
    m_popup->resize(width, m_popup->sizeHintForRow(0) * m_popup->count() + 2 * m_popup->frameWidth() + 2);
    QPoint at = mapToGlobal(QPoint(cursorRect().left(), height()));
    if (const auto *s = screen()) {
        const QRect area = s->availableGeometry();
        at.setX(qBound(area.left(), at.x(), area.right() - m_popup->width()));
        if (at.y() + m_popup->height() > area.bottom())
            at.setY(mapToGlobal(QPoint(0, 0)).y() - m_popup->height());
    }
    m_popup->move(at);
    m_popup->show();
    m_popup->raise();
}

void MaskEdit::acceptCompletion()
{
    auto *item = m_popup->currentItem();
    const int open = m_activeOpen;
    closeCompletion();
    if (!item || open < 0)
        return;
    // 커서 뒤의 ']'는 함께 바꾼다 — "[da|]"에서 고르면 "[date]" 하나가 된다.
    int end = cursorPosition();
    if (end < text().size() && text().at(end) == u']')
        ++end;
    setSelection(open, end - open);
    insert(u'[' + item->data(Qt::UserRole).toString() + u']');
}

bool MaskEdit::event(QEvent *event)
{
    if (event->type() == QEvent::ShortcutOverride || event->type() == QEvent::KeyPress) {
        auto *key = static_cast<QKeyEvent *>(event);
        const int k = key->key();
        const bool popup = isCompletionVisible()
            && (k == Qt::Key_Tab || k == Qt::Key_Backtab || k == Qt::Key_Escape || k == Qt::Key_Return || k == Qt::Key_Enter
                || k == Qt::Key_Up || k == Qt::Key_Down || k == Qt::Key_PageUp || k == Qt::Key_PageDown);
        const bool own = key->modifiers() == Qt::ControlModifier
            && (k == Qt::Key_Space || ((k == Qt::Key_Up || k == Qt::Key_Down) && !m_recent.isEmpty()));
        if (popup || own) {
            // 목록이 열린 동안 Tab · Enter · Esc는 대화상자(포커스 이동 · 기본 단추 · 닫기)보다 목록이 먼저 받는다.
            if (event->type() == QEvent::ShortcutOverride) {
                event->accept();
                return true;
            }
            keyPressEvent(key);
            return true;
        }
    }
    return QLineEdit::event(event);
}

void MaskEdit::keyPressEvent(QKeyEvent *event)
{
    const int k = event->key();
    if (isCompletionVisible()) {
        const int count = m_popup->count();
        const int row = m_popup->currentRow();
        switch (k) {
        case Qt::Key_Up: m_popup->setCurrentRow((row + count - 1) % count); event->accept(); return;
        case Qt::Key_Down: m_popup->setCurrentRow((row + 1) % count); event->accept(); return;
        case Qt::Key_PageUp: m_popup->setCurrentRow(0); event->accept(); return;
        case Qt::Key_PageDown: m_popup->setCurrentRow(count - 1); event->accept(); return;
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Tab: acceptCompletion(); event->accept(); return;
        case Qt::Key_Escape:
        case Qt::Key_Backtab: closeCompletion(); event->accept(); return;
        default: break;
        }
    }
    if (event->modifiers() == Qt::ControlModifier && k == Qt::Key_Space) {
        openCompletion();
        event->accept();
        return;
    }
    if (event->modifiers() == Qt::ControlModifier && (k == Qt::Key_Up || k == Qt::Key_Down) && !m_recent.isEmpty()) {
        m_recentAt = qBound(0, m_recentAt + (k == Qt::Key_Up ? 1 : -1), int(m_recent.size()) - 1);
        replaceAll(m_recent.at(m_recentAt));
        event->accept();
        return;
    }
    QLineEdit::keyPressEvent(event);
    if (event->text() == QStringLiteral("[") && !m_completions.isEmpty()) {
        const int open = openBracket();
        if (open >= 0 && open == cursorPosition() - 1) {
            m_activeOpen = open;
            updateCompletion();
        }
    }
}

void MaskEdit::focusInEvent(QFocusEvent *event)
{
    QLineEdit::focusInEvent(event);
    Q_EMIT hintChanged();
}

void MaskEdit::focusOutEvent(QFocusEvent *event)
{
    closeCompletion();
    QLineEdit::focusOutEvent(event);
}

} // namespace fm::ui

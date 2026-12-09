#include "fmwidgets/TokenPalette.h"

#include <fmstyle/ThemeManager.h>

#include <QCheckBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace fm::ui {

RangePicker::RangePicker(QWidget *parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setObjectName(QStringLiteral("fm.rangePicker"));
    QSizePolicy policy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
    setAccessibleName(tr("범위 선택: 화살표로 글자를 고르고 Shift로 넓힙니다"));
}

void RangePicker::setSample(const QString &text, const QList<int> &lengths)
{
    QStringList chars;
    const auto points = text.toUcs4();
    for (const char32_t point : points)
        chars.append(QString::fromUcs4(&point, 1));
    if (chars != m_chars) {
        m_chars = chars;
        m_anchor = m_caret = -1;
        updateGeometry();
    }
    m_lengths = lengths;
    update();
    Q_EMIT changed();
}

void RangePicker::setFromEnd(bool fromEnd)
{
    m_fromEnd = fromEnd;
    update();
    Q_EMIT changed();
}

QString RangePicker::token() const
{
    if (!hasSelection() || !m_formatter)
        return {};
    return m_formatter(first(), last(), int(m_chars.size()), m_fromEnd);
}

int RangePicker::emptyRows() const
{
    if (!hasSelection())
        return 0;
    // 앞에서 세면 시작 글자가 없는 행, 뒤에서 세면 끝 글자가 없는 행이 빈 값이 된다.
    const int count = int(m_chars.size());
    int empty = 0;
    for (const int length : m_lengths)
        if (m_fromEnd ? length < count - last() : length <= first())
            ++empty;
    return empty;
}

int RangePicker::cellWidth() const
{
    int width = 18;
    for (const auto &c : m_chars)
        width = qMax(width, fontMetrics().horizontalAdvance(c) + 8);
    return width;
}

int RangePicker::cellHeight() const
{
    return fontMetrics().height() * 2 + 6;
}

int RangePicker::heightForWidth(int width) const
{
    const int perRow = qMax(1, (width - 2) / cellWidth());
    const int rows = qMax(1, int((m_chars.size() + perRow - 1) / perRow));
    return rows * cellHeight() + 2;
}

QSize RangePicker::sizeHint() const
{
    return {240, heightForWidth(qMax(width(), 240))};
}

QSize RangePicker::minimumSizeHint() const
{
    return {cellWidth() * 4, heightForWidth(qMax(width(), cellWidth() * 4))};
}

int RangePicker::cellAt(const QPoint &point) const
{
    const int cell = cellWidth();
    const int perRow = qMax(1, (width() - 2) / cell);
    const int column = point.x() / cell;
    const int row = point.y() / cellHeight();
    if (column >= perRow)
        return -1;
    const int i = row * perRow + column;
    return i >= 0 && i < m_chars.size() ? i : -1;
}

void RangePicker::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    using fm::style::Token;
    const auto &colors = fm::style::ThemeManager::instance().colors();
    if (m_chars.isEmpty()) {
        painter.setPen(colors[Token::Fg3]);
        painter.drawText(rect(), Qt::AlignCenter, tr("미리보기에서 행을 고르세요"));
        return;
    }
    const int cell = cellWidth();
    const int perRow = qMax(1, (width() - 2) / cell);
    const int line = fontMetrics().height();
    const int height = cellHeight();
    const int count = int(m_chars.size());
    QFont small = font();
    small.setPointSizeF(qMax(6.0, font().pointSizeF() * 0.75));
    for (int i = 0; i < count; ++i) {
        const QRect box((i % perRow) * cell + 1, (i / perRow) * height + 1, cell - 2, height - 2);
        const bool in = hasSelection() && i >= first() && i <= last();
        painter.setPen(i == m_caret && hasFocus() ? colors[Token::Focus] : colors[Token::Line]);
        painter.setBrush(in ? colors[Token::AccentSoft] : colors[Token::Field]);
        painter.drawRoundedRect(box, 3, 3);
        painter.setPen(colors[Token::Fg]);
        painter.setFont(font());
        painter.drawText(QRect(box.left(), box.top() + 2, box.width(), line), Qt::AlignCenter, m_chars.at(i));
        // 칸 아래 작은 숫자: 앞에서 세면 1부터, 뒤에서 세면 -1부터.
        painter.setPen(colors[Token::Fg3]);
        painter.setFont(small);
        painter.drawText(QRect(box.left(), box.top() + line + 2, box.width(), line), Qt::AlignCenter,
                         QString::number(m_fromEnd ? -(count - i) : i + 1));
    }
}

void RangePicker::mousePressEvent(QMouseEvent *event)
{
    const int i = cellAt(event->position().toPoint());
    if (i < 0)
        return;
    if (!(event->modifiers() & Qt::ShiftModifier) || m_anchor < 0)
        m_anchor = i;
    m_caret = i;
    update();
    Q_EMIT changed();
}

void RangePicker::mouseMoveEvent(QMouseEvent *event)
{
    if (!(event->buttons() & Qt::LeftButton))
        return;
    const int i = cellAt(event->position().toPoint());
    if (i < 0 || i == m_caret)
        return;
    m_caret = i;
    update();
    Q_EMIT changed();
}

void RangePicker::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (cellAt(event->position().toPoint()) >= 0 && !token().isEmpty())
        Q_EMIT insertRequested();
}

void RangePicker::keyPressEvent(QKeyEvent *event)
{
    if (m_chars.isEmpty()) {
        QWidget::keyPressEvent(event);
        return;
    }
    const int count = int(m_chars.size());
    int next = m_caret < 0 ? 0 : m_caret;
    switch (event->key()) {
    case Qt::Key_Left: next = qMax(0, next - (m_caret < 0 ? 0 : 1)); break;
    case Qt::Key_Right: next = qMin(count - 1, next + (m_caret < 0 ? 0 : 1)); break;
    case Qt::Key_Home: next = 0; break;
    case Qt::Key_End: next = count - 1; break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (!token().isEmpty())
            Q_EMIT insertRequested();
        event->accept();
        return;
    default: QWidget::keyPressEvent(event); return;
    }
    if (!(event->modifiers() & Qt::ShiftModifier) || m_anchor < 0)
        m_anchor = next;
    m_caret = next;
    update();
    Q_EMIT changed();
    event->accept();
}

void RangePicker::focusInEvent(QFocusEvent *event)
{
    QWidget::focusInEvent(event);
    update();
}

void RangePicker::focusOutEvent(QFocusEvent *event)
{
    QWidget::focusOutEvent(event);
    update();
}

TokenPalette::TokenPalette(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);
    m_filter = new QLineEdit(this);
    m_filter->setObjectName(QStringLiteral("fm.tokenPalette.filter"));
    m_filter->setPlaceholderText(tr("토큰 찾기"));
    m_filter->setClearButtonEnabled(true);
    m_filter->setAccessibleName(tr("토큰 찾기"));
    layout->addWidget(m_filter);
    m_tree = new QTreeWidget(this);
    m_tree->setObjectName(QStringLiteral("fm.tokenPalette.tokens"));
    m_tree->setColumnCount(2);
    m_tree->setHeaderLabels({tr("토큰"), tr("이 행 값")});
    m_tree->setRootIsDecorated(false);
    m_tree->setUniformRowHeights(true);
    m_tree->setAccessibleName(tr("토큰 목록: Enter 넣기, Ctrl+Enter 넣고 머물기"));
    m_tree->header()->setStretchLastSection(true);
    m_tree->setColumnWidth(0, 150);
    layout->addWidget(m_tree, 1);
    auto *rangeTitle = new QLabel(tr("범위 선택 (선택한 행의 이름)"), this);
    layout->addWidget(rangeTitle);
    m_range = new RangePicker(this);
    layout->addWidget(m_range);
    rangeTitle->setBuddy(m_range);
    auto *row = new QHBoxLayout;
    layout->addLayout(row);
    m_fromEnd = new QCheckBox(tr("뒤에서 세기"), this);
    m_fromEnd->setObjectName(QStringLiteral("fm.tokenPalette.fromEnd"));
    row->addWidget(m_fromEnd);
    row->addStretch();
    m_insert = new QPushButton(tr("넣기"), this);
    m_insert->setObjectName(QStringLiteral("fm.tokenPalette.insertRange"));
    m_insert->setAutoDefault(false);
    m_insert->setEnabled(false);
    row->addWidget(m_insert);
    m_rangeInfo = new QLabel(this);
    m_rangeInfo->setObjectName(QStringLiteral("fm.tokenPalette.rangeInfo"));
    m_rangeInfo->setWordWrap(true);
    layout->addWidget(m_rangeInfo);
    connect(m_filter, &QLineEdit::textChanged, this, &TokenPalette::refill);
    connect(m_tree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem *item) { emitItem(item, false); });
    connect(m_range, &RangePicker::changed, this, &TokenPalette::updateRange);
    connect(m_range, &RangePicker::insertRequested, this, [this] {
        if (!m_range->token().isEmpty())
            Q_EMIT insertRequested(m_range->token(), false, false);
    });
    connect(m_fromEnd, &QCheckBox::toggled, m_range, &RangePicker::setFromEnd);
    connect(m_insert, &QPushButton::clicked, this, [this] {
        if (!m_range->token().isEmpty())
            Q_EMIT insertRequested(m_range->token(), false, false);
    });
    m_tree->installEventFilter(this);
    m_filter->installEventFilter(this);
    updateRange();
}

void TokenPalette::setItems(const QList<Item> &items)
{
    m_items = items;
    refill();
}

void TokenPalette::refill()
{
    m_tree->clear();
    const QString needle = m_filter->text().trimmed();
    QHash<QString, QTreeWidgetItem *> groups;
    QTreeWidgetItem *firstChild = nullptr;
    for (int i = 0; i < m_items.size(); ++i) {
        const auto &item = m_items.at(i);
        if (!needle.isEmpty() && !item.shown.contains(needle, Qt::CaseInsensitive) && !item.label.contains(needle, Qt::CaseInsensitive))
            continue;
        auto *&group = groups[item.group];
        if (!group) {
            group = new QTreeWidgetItem(m_tree, {item.group});
            group->setFirstColumnSpanned(true);
            group->setFlags(Qt::ItemIsEnabled);
            QFont bold = group->font(0);
            bold.setBold(true);
            group->setFont(0, bold);
        }
        auto *child = new QTreeWidgetItem(group, {item.shown + QStringLiteral("  ") + item.label});
        child->setToolTip(0, item.label);
        child->setData(0, Qt::UserRole, i);
        child->setData(0, Qt::AccessibleTextRole, item.shown + u' ' + item.label);
        if (!firstChild)
            firstChild = child;
    }
    m_tree->expandAll();
    if (firstChild)
        m_tree->setCurrentItem(firstChild);
    refreshValues();
}

void TokenPalette::refreshValues()
{
    for (int g = 0; g < m_tree->topLevelItemCount(); ++g) {
        auto *group = m_tree->topLevelItem(g);
        for (int c = 0; c < group->childCount(); ++c) {
            auto *child = group->child(c);
            const int i = child->data(0, Qt::UserRole).toInt();
            const QString value = m_values && i >= 0 && i < m_items.size() ? m_values(m_items.at(i)) : QString();
            child->setText(1, value);
            child->setToolTip(1, value);
        }
    }
}

void TokenPalette::emitItem(const QTreeWidgetItem *child, bool stay)
{
    if (!child || !child->parent())
        return;
    const int i = child->data(0, Qt::UserRole).toInt();
    if (i >= 0 && i < m_items.size())
        Q_EMIT insertRequested(m_items.at(i).body, m_items.at(i).raw, stay);
}

void TokenPalette::updateRange()
{
    const QString token = m_range->token();
    m_insert->setEnabled(!token.isEmpty());
    if (token.isEmpty()) {
        m_rangeInfo->setText(tr("글자 칸을 끌거나 화살표 · Shift로 고르세요."));
        return;
    }
    const int empty = m_range->emptyRows();
    m_rangeInfo->setText(empty ? tr("[%1] · 이름이 짧아 비는 행 %2개").arg(token).arg(empty) : tr("[%1] · 모든 행에 값이 있습니다").arg(token));
}

bool TokenPalette::eventFilter(QObject *object, QEvent *event)
{
    if (event->type() != QEvent::KeyPress)
        return QWidget::eventFilter(object, event);
    const auto *key = static_cast<QKeyEvent *>(event);
    const bool enter = key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter;
    const bool stay = key->modifiers() & Qt::ControlModifier;
    if (object == m_filter && (key->key() == Qt::Key_Down || enter)) {
        QTreeWidgetItem *current = m_tree->currentItem();
        for (int g = 0; g < m_tree->topLevelItemCount() && (!current || !current->parent()); ++g)
            if (m_tree->topLevelItem(g)->childCount())
                current = m_tree->topLevelItem(g)->child(0);
        if (!current || !current->parent())
            return false;
        m_tree->setCurrentItem(current);
        if (enter)
            emitItem(current, stay);
        else
            m_tree->setFocus(Qt::OtherFocusReason);
        return true;
    }
    if (object == m_tree && enter) {
        emitItem(m_tree->currentItem(), stay);
        return true;
    }
    return QWidget::eventFilter(object, event);
}

} // namespace fm::ui

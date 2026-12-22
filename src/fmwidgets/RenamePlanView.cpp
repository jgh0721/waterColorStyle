#include "fmwidgets/RenamePlanView.h"

#include <fmstyle/ThemeManager.h>

#include <QApplication>
#include <QDateTime>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QKeyEvent>
#include <QLineEdit>
#include <QLocale>
#include <QPainter>
#include <QScrollBar>

namespace fm::ui {

namespace {

using State = RenamePlanRow::State;

QRect centeredCheckRect(QStyle *style, const QStyleOptionViewItem &item)
{
    const auto size = style->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &item, item.widget).size();
    return QStyle::alignedRect(item.direction, Qt::AlignCenter, size, item.rect);
}

bool dimmed(const RenamePlanRow &row)
{
    return row.state == State::Excluded || row.state == State::Skipped;
}

QString defaultStatus(const RenamePlanRow &row)
{
    switch (row.state) {
    case State::Changed: return QObject::tr("정상");
    case State::Unchanged: return QObject::tr("변경 없음");
    case State::Excluded: return QObject::tr("제외");
    case State::Skipped: return QObject::tr("건너뜀");
    case State::Error: break;
    }
    return QObject::tr("오류");
}

// 조각을 왼쪽부터 잇고, 넘치면 마지막에 보이는 조각을 줄임표로 끝낸다.
void drawParts(QPainter *painter, const QList<RenamePart> &parts, const QRect &rect, const QFont &font, bool selected, bool dim,
               const QPalette &palette)
{
    const QColor muted = fm::style::ThemeManager::instance().colors()[fm::style::Token::Fg3];
    const int ellipsis = QFontMetrics(font).horizontalAdvance(QStringLiteral("…"));
    int x = rect.left();
    for (int i = 0; i < parts.size(); ++i) {
        const auto &part = parts.at(i);
        if (part.text.isEmpty())
            continue;
        QFont partFont = font;
        partFont.setItalic(part.tone == RenameTone::Manual);
        painter->setFont(partFont);
        const QFontMetrics metrics(partFont);
        const QColor color = selected ? palette.color(QPalette::HighlightedText)
                             : dim ? muted
                             : part.tone == RenameTone::Plain || part.tone == RenameTone::Manual ? palette.color(QPalette::Text)
                                                                                                 : renameToneColor(part.tone);
        painter->setPen(color);
        const int width = metrics.horizontalAdvance(part.text);
        const bool last = i + 1 == parts.size();
        if (x + width > rect.right() - (last ? 0 : ellipsis)) {
            const QString shown = metrics.elidedText(part.text, Qt::ElideRight, qMax(0, rect.right() - x));
            painter->drawText(QRect(x, rect.top(), rect.right() - x, rect.height()), Qt::AlignLeft | Qt::AlignVCenter,
                              shown.endsWith(QStringLiteral("…")) ? shown : shown + QStringLiteral("…"));
            return;
        }
        painter->drawText(QRect(x, rect.top(), width + 1, rect.height()), Qt::AlignLeft | Qt::AlignVCenter, part.text);
        x += width;
    }
}

} // namespace

RenamePlanModel::RenamePlanModel(QObject *parent)
    : QAbstractTableModel(parent)
    , m_dateTitle(tr("수정 날짜"))
{
}

bool RenamePlanModel::accepts(const RenamePlanRow &row) const
{
    switch (m_filter) {
    case Changed: return row.state == State::Changed;
    case Errors: return row.state == State::Error || row.state == State::Skipped;
    case Warnings: return row.warning;
    case Unchanged: return row.state == State::Unchanged || row.state == State::Excluded;
    default: return true;
    }
}

void RenamePlanModel::rebuild()
{
    m_visible.clear();
    m_visible.reserve(m_rows.size());
    for (int i = 0; i < m_rows.size(); ++i)
        if (accepts(m_rows.at(i)))
            m_visible.append(i);
    // key → 보이는 행. 계획을 다시 세울 때마다 선택을 되돌리므로 찾기를 상수 시간으로 둔다.
    int largest = -1;
    for (const auto &row : std::as_const(m_rows))
        largest = qMax(largest, row.key);
    m_rowOfKey.fill(-1, largest + 1);
    for (int i = 0; i < m_visible.size(); ++i)
        if (const int key = m_rows.at(m_visible.at(i)).key; key >= 0)
            m_rowOfKey[key] = i;
}

void RenamePlanModel::setRows(QList<RenamePlanRow> rows)
{
    beginResetModel();
    m_rows = std::move(rows);
    m_counts.fill(0);
    for (const auto &row : std::as_const(m_rows)) {
        ++m_counts[All];
        if (row.state == State::Changed)
            ++m_counts[Changed];
        if (row.state == State::Error || row.state == State::Skipped)
            ++m_counts[Errors];
        if (row.warning)
            ++m_counts[Warnings];
        if (row.state == State::Unchanged || row.state == State::Excluded)
            ++m_counts[Unchanged];
    }
    // 1줄/2줄은 가장 긴 이름만으로 정한다. 행마다 폭을 재면 10만 행에서 계획마다 느려진다.
    qsizetype longest = 0;
    for (const auto &row : std::as_const(m_rows))
        longest = qMax(longest, qMax(row.original.size(), row.proposed.size()));
    m_longest.clear();
    for (const auto &row : std::as_const(m_rows)) {
        for (const auto *name : {&row.original, &row.proposed})
            if (name->size() * 4 >= longest * 3)
                m_longest.append(*name);
        if (m_longest.size() > 200)
            break;
    }
    rebuild();
    endResetModel();
}

void RenamePlanModel::setDateTitle(const QString &title)
{
    if (title == m_dateTitle)
        return;
    m_dateTitle = title;
    Q_EMIT headerDataChanged(Qt::Horizontal, Date, Date);
}

void RenamePlanModel::setFilter(Filter filter)
{
    if (filter == m_filter)
        return;
    beginResetModel();
    m_filter = filter;
    rebuild();
    endResetModel();
}

void RenamePlanModel::setPaired(bool paired)
{
    if (paired == m_paired)
        return;
    m_paired = paired;
    Q_EMIT headerDataChanged(Qt::Horizontal, Original, Original);
    if (!m_visible.isEmpty())
        Q_EMIT dataChanged(index(0, Original), index(int(m_visible.size()) - 1, Original));
}

const RenamePlanRow *RenamePlanModel::rowAt(int row) const
{
    return row >= 0 && row < m_visible.size() ? &m_rows.at(m_visible.at(row)) : nullptr;
}

int RenamePlanModel::rowOfKey(int key) const
{
    return key >= 0 && key < m_rowOfKey.size() ? m_rowOfKey.at(key) : -1;
}

QList<RenamePart> RenamePlanModel::partsOf(const RenamePlanRow &row) const
{
    if (dimmed(row))
        return {{row.original, RenameTone::Plain}};
    if (m_parts)
        return m_parts(row.key);
    return {{row.proposed, row.manual ? RenameTone::Manual : RenameTone::Plain}};
}

QString RenamePlanModel::statusOf(const RenamePlanRow &row) const
{
    return m_status ? m_status(row.key) : defaultStatus(row);
}

int RenamePlanModel::nameWidth(const QFontMetrics &metrics) const
{
    int width = 0;
    for (const auto &name : m_longest)
        width = qMax(width, metrics.horizontalAdvance(name));
    return width;
}

int RenamePlanModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_visible.size());
}

int RenamePlanModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant RenamePlanModel::data(const QModelIndex &index, int role) const
{
    const auto *row = rowAt(index.row());
    if (!row)
        return {};
    using fm::style::Token;
    const auto &colors = fm::style::ThemeManager::instance().colors();
    const int column = index.column();
    if (role == KeyRole)
        return row->key;
    if (role == ManualRole)
        return row->manual;
    if (role == Qt::CheckStateRole && column == Include)
        return row->state == State::Excluded ? Qt::Unchecked : Qt::Checked;
    if (role == Qt::DisplayRole || role == Qt::EditRole) {
        const QString proposed = dimmed(*row) ? row->original : row->proposed;
        switch (column) {
        case Order: return QString::number(m_visible.at(index.row()) + 1);
        case Original: return m_paired ? row->original + QStringLiteral("\n  ↳ ") + proposed : row->original;
        case Proposed: return proposed;
        case Size: return row->directory ? tr("폴더") : row->size < 0 ? QString() : QLocale().formattedDataSize(row->size);
        case Date: return row->date.isValid() ? QLocale().toString(row->date, QLocale::ShortFormat) : QString();
        case Status: return statusOf(*row);
        default: return {};
        }
    }
    if (role == Qt::ToolTipRole) {
        if (column == Include)
            return tr("이번 이름 바꾸기에 포함 · Space로 빼기");
        return m_toolTip ? m_toolTip(row->key) : statusOf(*row);
    }
    if (role == Qt::ForegroundRole) {
        if (row->state == State::Error)
            return colors[Token::Danger];
        if (dimmed(*row))
            return colors[Token::Fg3];
        if (column == Status && row->warning)
            return colors[Token::Warn];
        return {};
    }
    if (role == Qt::BackgroundRole && row->state == State::Error)
        return colors[Token::DangerBg];
    if (role == Qt::FontRole && column == Proposed && row->manual) {
        QFont font;
        font.setItalic(true);
        return font;
    }
    // 두 이름 열만 왼쪽 — 순서 · 크기 · 날짜 · 상태는 머리글과 같이 가운데.
    if (role == Qt::TextAlignmentRole && column != Original && column != Proposed && column != Include)
        return int(Qt::AlignCenter);
    return {};
}

QVariant RenamePlanModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal)
        return {};
    if (role == Qt::ToolTipRole) {
        if (section == Order)
            return tr("번호 순서 바꾸기");
        if (section == Original)
            return tr("이름순으로 번호 매기기");
        if (section == Include)
            return tr("체크를 풀면 이번 이름 바꾸기에서 빠지고 번호를 차지하지 않습니다.");
        return {};
    }
    if (role == Qt::TextAlignmentRole)
        return int(Qt::AlignCenter);
    if (role != Qt::DisplayRole)
        return {};
    switch (section) {
    case Include: return QString();
    case Order: return tr("순서 ▾");
    case Original: return m_paired ? tr("원래 이름 → 새 이름") : tr("원래 이름 ↕");
    case Proposed: return tr("새 이름");
    case Size: return tr("크기");
    case Date: return m_dateTitle;
    case Status: return tr("상태");
    default: return {};
    }
}

Qt::ItemFlags RenamePlanModel::flags(const QModelIndex &index) const
{
    auto result = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
    if (index.column() == Include)
        result |= Qt::ItemIsUserCheckable;
    if (index.column() == Proposed)
        if (const auto *row = rowAt(index.row()); row && row->state != State::Excluded)
            result |= Qt::ItemIsEditable;
    return result;
}

bool RenamePlanModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    const auto *row = rowAt(index.row());
    if (!row)
        return false;
    if (index.column() == Include && role == Qt::CheckStateRole) {
        Q_EMIT includeToggled(row->key);
        return true;
    }
    if (index.column() == Proposed && role == Qt::EditRole) {
        const auto list = value.toList();
        if (list.size() != 2)
            return false;
        const QString name = list.at(0).toString();
        if (name.isEmpty() || name == (dimmed(*row) ? row->original : row->proposed))
            return false;
        Q_EMIT edited(row->key, name, list.at(1).toInt());
        return true;
    }
    return false;
}

bool RenamePlanDelegate::editorEvent(QEvent *event, QAbstractItemModel *model, const QStyleOptionViewItem &option,
                                     const QModelIndex &index)
{
    if (index.column() != RenamePlanModel::Include || (event->type() != QEvent::MouseButtonPress
        && event->type() != QEvent::MouseButtonRelease && event->type() != QEvent::MouseButtonDblClick))
        return QStyledItemDelegate::editorEvent(event, model, option, index);

    const auto *mouse = static_cast<QMouseEvent *>(event);
    if (mouse->button() != Qt::LeftButton || !(option.state & QStyle::State_Enabled))
        return false;
    QStyleOptionViewItem item(option);
    initStyleOption(&item, index);
    auto *style = item.widget ? item.widget->style() : QApplication::style();
    if (!centeredCheckRect(style, item).contains(mouse->position().toPoint()))
        return false;
    return event->type() != QEvent::MouseButtonRelease
        || model->setData(index, item.checkState == Qt::Checked ? Qt::Unchecked : Qt::Checked, Qt::CheckStateRole);
}

void RenamePlanDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const auto *model = qobject_cast<const RenamePlanModel *>(index.model());
    const bool colored = model
        && (index.column() == RenamePlanModel::Proposed || (index.column() == RenamePlanModel::Original && model->isPaired()));
    const auto *row = model ? model->rowAt(index.row()) : nullptr;
    const bool check = model && index.column() == RenamePlanModel::Include;
    if ((!colored && !check) || !row) {
        QStyledItemDelegate::paint(painter, option, index);
        return;
    }
    QStyleOptionViewItem item(option);
    initStyleOption(&item, index);
    item.text.clear();
    const QWidget *widget = item.widget;
    QStyle *style = widget ? widget->style() : QApplication::style();
    if (check) {
        const auto rect = centeredCheckRect(style, item);
        item.features &= ~QStyleOptionViewItem::HasCheckIndicator;
        style->drawControl(QStyle::CE_ItemViewItem, &item, painter, widget);
        item.rect = rect;
        item.state &= ~QStyle::State_HasFocus;
        item.state |= item.checkState == Qt::Checked ? QStyle::State_On : QStyle::State_Off;
        style->drawPrimitive(QStyle::PE_IndicatorItemViewItemCheck, &item, painter, widget);
        return;
    }
    style->drawControl(QStyle::CE_ItemViewItem, &item, painter, widget);
    const QRect rect = style->subElementRect(QStyle::SE_ItemViewItemText, &item, widget).adjusted(3, 0, -3, 0);
    const bool selected = item.state & QStyle::State_Selected;
    const auto parts = model->partsOf(*row);
    painter->save();
    painter->setClipRect(rect);
    if (index.column() == RenamePlanModel::Original) {
        const QFontMetrics metrics(item.font);
        const int line = metrics.height();
        const int top = rect.top() + (rect.height() - 2 * line) / 2;
        painter->setFont(item.font);
        painter->setPen(selected ? item.palette.color(QPalette::HighlightedText) : item.palette.color(QPalette::Text));
        painter->drawText(QRect(rect.left(), top, rect.width(), line), Qt::AlignLeft | Qt::AlignVCenter,
                          metrics.elidedText(row->original, Qt::ElideMiddle, rect.width()));
        QList<RenamePart> second{{QStringLiteral("  ↳ "), RenameTone::Plain}};
        second += parts;
        drawParts(painter, second, QRect(rect.left(), top + line, rect.width(), line), item.font, selected, dimmed(*row), item.palette);
    } else {
        drawParts(painter, parts, rect, item.font, selected, dimmed(*row), item.palette);
    }
    painter->restore();
}

QWidget *RenamePlanDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    if (index.column() != RenamePlanModel::Proposed)
        return QStyledItemDelegate::createEditor(parent, option, index);
    auto *editor = new QLineEdit(parent);
    editor->setObjectName(QStringLiteral("fm.renamePlan.editor"));
    editor->setToolTip(tr("Enter 모든 행 (왼쪽 기준) · Shift+Enter 모든 행 (오른쪽 기준) · Ctrl+Enter 이 행만 · Esc 취소"));
    return editor;
}

void RenamePlanDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    auto *line = qobject_cast<QLineEdit *>(editor);
    if (!line) {
        QStyledItemDelegate::setEditorData(editor, index);
        return;
    }
    const QString value = index.data(Qt::EditRole).toString();
    line->setText(value);
    const auto dot = value.lastIndexOf(u'.');
    line->setSelection(0, dot > 0 ? int(dot) : int(value.size()));
}

void RenamePlanDelegate::setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const
{
    auto *line = qobject_cast<QLineEdit *>(editor);
    if (!line) {
        QStyledItemDelegate::setModelData(editor, model, index);
        return;
    }
    model->setData(index, QVariantList{line->text(), line->property("fm.renameMode").toInt()}, Qt::EditRole);
}

bool RenamePlanDelegate::eventFilter(QObject *object, QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        const auto *key = static_cast<QKeyEvent *>(event);
        if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter)
            object->setProperty("fm.renameMode", key->modifiers() & Qt::ControlModifier ? 2 : key->modifiers() & Qt::ShiftModifier ? 1 : 0);
    }
    return QStyledItemDelegate::eventFilter(object, event);
}

RenamePlanView::RenamePlanView(QWidget *parent)
    : QTableView(parent)
    , m_model(new RenamePlanModel(this))
{
    setModel(m_model);
    setItemDelegate(new RenamePlanDelegate(this));
    setSelectionBehavior(SelectRows);
    setSelectionMode(SingleSelection);
    setEditTriggers(NoEditTriggers);  // F2는 대화상자에서 "백그라운드로" — 편집은 F4 · 두 번 클릭
    setWordWrap(false);
    setTextElideMode(Qt::ElideMiddle);
    verticalHeader()->hide();
    verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    auto *header = horizontalHeader();
    header->setSectionsClickable(true);
    header->setHighlightSections(false);
    header->setDefaultAlignment(Qt::AlignCenter);
    header->setSectionResizeMode(QHeaderView::Interactive);
    header->setSectionResizeMode(RenamePlanModel::Original, QHeaderView::Stretch);
    header->setSectionResizeMode(RenamePlanModel::Proposed, QHeaderView::Stretch);
    header->setSectionResizeMode(RenamePlanModel::Include, QHeaderView::Fixed);
    setColumnWidth(RenamePlanModel::Include, 28);
    measureColumns();
    connect(header, &QHeaderView::sectionClicked, this, [this, header](int section) {
        if (section == RenamePlanModel::Original)
            Q_EMIT nameOrderRequested();
        else if (section == RenamePlanModel::Order)
            Q_EMIT orderMenuRequested(header->mapToGlobal(QPoint(header->sectionViewportPosition(section), header->height())));
    });
    connect(this, &QAbstractItemView::doubleClicked, this, [this](const QModelIndex &index) {
        if (index.isValid() && index.column() != RenamePlanModel::Include)
            edit(index.sibling(index.row(), RenamePlanModel::Proposed));
    });
    connect(selectionModel(), &QItemSelectionModel::currentRowChanged, this, [this] { Q_EMIT currentKeyChanged(currentKey()); });
    connect(m_model, &QAbstractItemModel::modelReset, this, &RenamePlanView::updatePaired);
    updatePaired();
}

void RenamePlanView::setMode(int mode)
{
    m_mode = mode;
    updatePaired();
}

void RenamePlanView::updatePaired()
{
    // 규칙 · 토큰 패널 사이에서는 목록이 좁다(1150 px 창에서 약 540 px). 크기 → 날짜 열이 먼저 비켜 주고,
    // 그래도 모자라면(자동) 두 줄로 묶는다. 두 줄이면 이름 열이 하나라 날짜 · 크기가 다시 들어올 수 있다.
    const int sizeWidth = m_sizeWidth, dateWidth = m_dateWidth;
    const int names = m_model->nameWidth(fontMetrics()) + 16;
    const int base = viewport()->width() - columnWidth(RenamePlanModel::Include) - columnWidth(RenamePlanModel::Order)
                     - columnWidth(RenamePlanModel::Status);
    const auto room = [&](bool size, bool date) { return base - (size ? sizeWidth : 0) - (date ? dateWidth : 0); };
    bool paired = m_mode == 1, size = true, date = true;
    const int need = paired ? names : 2 * names;
    if (room(true, true) < need) {
        size = false;
        if (room(false, true) < need) {
            date = false;
            if (m_mode == 2 && room(false, false) < 2 * names) {
                paired = true;
                date = room(false, true) >= names;
                size = date && room(true, true) >= names;
            }
        }
    }
    setColumnHidden(RenamePlanModel::Size, !size);
    setColumnHidden(RenamePlanModel::Date, !date);
    if (size)
        setColumnWidth(RenamePlanModel::Size, qMax(columnWidth(RenamePlanModel::Size), sizeWidth));
    if (date)
        setColumnWidth(RenamePlanModel::Date, qMax(columnWidth(RenamePlanModel::Date), dateWidth));
    m_model->setPaired(paired);
    setColumnHidden(RenamePlanModel::Proposed, paired);
    verticalHeader()->setDefaultSectionSize(fontMetrics().height() * (paired ? 2 : 1) + 12);
}

void RenamePlanView::resizeEvent(QResizeEvent *event)
{
    QTableView::resizeEvent(event);
    updatePaired();
}

void RenamePlanView::changeEvent(QEvent *event)
{
    QTableView::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange || event->type() == QEvent::LocaleChange) {
        measureColumns();
        updatePaired();
    }
}

void RenamePlanView::measureColumns()
{
    // 값과 머리글이 줄임 없이 들어가는 폭(좌우 여백 포함). 날짜는 이 PC의 짧은 형식에서 가장 넓은 시각(두 자리 월 · 일 · 시)으로 잰다.
    // 상태는 짧은 상태 글자까지만 — 긴 오류는 줄이고 풍선 도움말과 마스크 아래 설명 줄에서 다 보인다.
    const QFontMetrics cell(font());
    const QFontMetrics head(horizontalHeader()->font());
    constexpr int padding = 20;
    const auto fit = [&](int section, const QStringList &values) {
        int width = head.horizontalAdvance(m_model->headerData(section, Qt::Horizontal, Qt::DisplayRole).toString()) + padding + 4;
        for (const auto &value : values)
            width = qMax(width, cell.horizontalAdvance(value) + padding);
        return width;
    };
    const QLocale locale;
    const QDate day(2026, 12, 28);
    m_sizeWidth = fit(RenamePlanModel::Size, {locale.formattedDataSize(qint64(1023) * 1024 * 1024 + qint64(1013) * 1024), RenamePlanModel::tr("폴더")});
    m_dateWidth = fit(RenamePlanModel::Date, {locale.toString(QDateTime(day, QTime(10, 58)), QLocale::ShortFormat),
                                              locale.toString(QDateTime(day, QTime(22, 58)), QLocale::ShortFormat)});
    setColumnWidth(RenamePlanModel::Order, fit(RenamePlanModel::Order, {QStringLiteral("100000")}));
    setColumnWidth(RenamePlanModel::Size, m_sizeWidth);
    setColumnWidth(RenamePlanModel::Date, m_dateWidth);
    setColumnWidth(RenamePlanModel::Status, fit(RenamePlanModel::Status, {QObject::tr("변경 없음"), QObject::tr("번호 붙임"), QObject::tr("건너뜀")}));
}

int RenamePlanView::preferredWidth(int nameWidth) const
{
    // updatePaired()가 크기 · 날짜를 숨기지 않는 너비: 고정 열 + 이름 두 열(글자 폭 + 16) + 틀 + 세로 스크롤 막대.
    const int names = qMax(nameWidth, m_model->nameWidth(fontMetrics())) + 16;
    return 2 * frameWidth() + verticalScrollBar()->sizeHint().width() + columnWidth(RenamePlanModel::Include)
           + columnWidth(RenamePlanModel::Order) + columnWidth(RenamePlanModel::Status) + m_sizeWidth + m_dateWidth + 2 * names;
}

int RenamePlanView::currentKey() const
{
    const QModelIndex index = currentIndex();
    return index.isValid() ? index.data(RenamePlanModel::KeyRole).toInt() : -1;
}

void RenamePlanView::selectKey(int key, bool scroll)
{
    const int row = m_model->rowOfKey(key);
    if (row < 0)
        return;
    const QModelIndex index = m_model->index(row, RenamePlanModel::Original);
    selectionModel()->setCurrentIndex(index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    if (scroll)
        scrollTo(index);
}

void RenamePlanView::keyPressEvent(QKeyEvent *event)
{
    const QModelIndex index = currentIndex();
    const auto modifiers = event->modifiers() & ~Qt::KeypadModifier;
    if (index.isValid() && event->key() == Qt::Key_Space && modifiers == Qt::NoModifier) {
        m_model->setData(index.sibling(index.row(), RenamePlanModel::Include), Qt::Unchecked, Qt::CheckStateRole);
        event->accept();
        return;
    }
    if (index.isValid() && (event->key() == Qt::Key_Up || event->key() == Qt::Key_Down) && modifiers == Qt::AltModifier) {
        Q_EMIT moveRequested(currentKey(), event->key() == Qt::Key_Up ? -1 : 1);
        event->accept();
        return;
    }
    if (index.isValid() && event->key() == Qt::Key_F4 && modifiers == Qt::NoModifier) {
        edit(index.sibling(index.row(), RenamePlanModel::Proposed));
        event->accept();
        return;
    }
    if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) && modifiers == Qt::NoModifier && state() != EditingState) {
        Q_EMIT returnRequested();
        event->accept();
        return;
    }
    QTableView::keyPressEvent(event);
}

} // namespace fm::ui

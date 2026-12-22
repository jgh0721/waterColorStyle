#pragma once

#include "fmwidgets/RenameParts.h"

#include <QAbstractTableModel>
#include <QDateTime>
#include <QStyledItemDelegate>
#include <QTableView>

#include <array>
#include <functional>

namespace fm::ui {

/// 이름 변경 미리보기의 한 행. key는 제품의 원본 번호다(선택 복원 · 제외 · 직접 입력에 그대로 돌려준다).
struct RenamePlanRow
{
    enum class State : quint8 { Changed, Unchanged, Error, Excluded, Skipped };
    int key = -1;
    QString original;   ///< 원래 이름(잎 이름)
    QString proposed;   ///< 새 이름(제외 · 건너뜀이면 원래 이름)
    State state = State::Changed;
    bool warning = false;
    bool manual = false;     ///< 행마다 직접 입력한 이름(기울임)
    bool directory = false;
    qint64 size = -1;        ///< 바이트, 모르면 -1
    QDateTime date;          ///< 날짜 열에 보일 값(제품이 기준 · 보정을 적용해 넘긴다)
};

/// 가상 스크롤 미리보기 모델: 행 수가 10만이어도 보이는 행만 그린다. 새 이름의 출처별 조각 · 상태 글 ·
/// 도움말은 보이는 행에서만 공급자를 불러 만든다.
class RenamePlanModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column { Include, Order, Original, Proposed, Size, Date, Status, ColumnCount };
    enum Filter { All, Changed, Errors, Warnings, Unchanged, FilterCount };
    static constexpr int KeyRole = Qt::UserRole + 1;
    static constexpr int ManualRole = Qt::UserRole + 2;
    using PartsProvider = std::function<QList<RenamePart>(int key)>;
    using TextProvider = std::function<QString(int key)>;

    explicit RenamePlanModel(QObject *parent = nullptr);

    void setRows(QList<RenamePlanRow> rows);
    const QList<RenamePlanRow> &rows() const { return m_rows; }
    void setPartsProvider(PartsProvider provider) { m_parts = std::move(provider); }
    void setStatusProvider(TextProvider provider) { m_status = std::move(provider); }
    void setToolTipProvider(TextProvider provider) { m_toolTip = std::move(provider); }
    void setDateTitle(const QString &title);

    void setFilter(Filter filter);
    Filter filter() const { return m_filter; }
    void setPaired(bool paired);
    bool isPaired() const { return m_paired; }

    const RenamePlanRow *rowAt(int row) const;
    int rowOfKey(int key) const;
    int count(Filter filter) const { return m_counts[filter]; }
    QList<RenamePart> partsOf(const RenamePlanRow &row) const;
    QString statusOf(const RenamePlanRow &row) const;
    static bool isError(const RenamePlanRow &row) { return row.state == RenamePlanRow::State::Error; }
    /// 가장 긴 원래 · 새 이름 폭 — 자동 1줄/2줄 판단용.
    int nameWidth(const QFontMetrics &metrics) const;

    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role) override;

Q_SIGNALS:
    /// 행 앞 체크 · Space — 이번 이름 바꾸기에서 빼기/다시 넣기.
    void includeToggled(int key);
    /// 새 이름 칸 편집. mode 0 모든 행(왼쪽 기준) · 1 모든 행(오른쪽 기준) · 2 이 행만.
    void edited(int key, const QString &name, int mode);

private:
    bool accepts(const RenamePlanRow &row) const;
    void rebuild();

    QList<RenamePlanRow> m_rows;
    QList<int> m_visible;
    QList<int> m_rowOfKey;
    QStringList m_longest;
    std::array<int, FilterCount> m_counts{};
    Filter m_filter = All;
    bool m_paired = false;
    QString m_dateTitle;
    PartsProvider m_parts;
    TextProvider m_status;
    TextProvider m_toolTip;
};

/// 새 이름(과 2줄 모드의 원래 이름 칸)을 출처 색 조각으로 그리고, 새 이름 편집 키(Enter · Shift+Enter ·
/// Ctrl+Enter)를 편집 방식으로 넘긴다.
class RenamePlanDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    bool editorEvent(QEvent *event, QAbstractItemModel *model, const QStyleOptionViewItem &option, const QModelIndex &index) override;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const override;

protected:
    bool eventFilter(QObject *object, QEvent *event) override;
};

/// 미리보기 목록. Space 제외 · Alt+↑↓ 순서 · F4/두 번 클릭 새 이름 편집 · Enter 입력 칸으로.
/// 보기 1줄 · 2줄 · 자동: 좁으면 크기 → 날짜 열을 먼저 숨기고, 그래도 모자랄 때(자동) 원래 · 새 이름을 두 줄로 묶는다.
class RenamePlanView : public QTableView
{
    Q_OBJECT

public:
    explicit RenamePlanView(QWidget *parent = nullptr);
    RenamePlanModel *planModel() const { return m_model; }
    /// 0 한 줄 · 1 두 줄 · 2 자동.
    void setMode(int mode);
    int mode() const { return m_mode; }
    int currentKey() const;
    void selectKey(int key, bool scroll = true);
    /// 모든 열(순서 · 두 이름 · 크기 · 날짜 · 상태)이 한 줄로, 줄임 없이 보이는 너비 — 틀과 세로 스크롤 막대 포함.
    /// nameWidth는 이름 열 글자 폭(여백 제외). 목록의 가장 긴 이름이 더 길면 그쪽을 쓴다.
    int preferredWidth(int nameWidth = 0) const;

Q_SIGNALS:
    void moveRequested(int key, int delta);
    void returnRequested();
    void currentKeyChanged(int key);
    void orderMenuRequested(const QPoint &globalPos);
    void nameOrderRequested();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void updatePaired();
    void measureColumns();

    RenamePlanModel *m_model;
    int m_mode = 2;
    int m_sizeWidth = 84;
    int m_dateWidth = 128;
};

} // namespace fm::ui

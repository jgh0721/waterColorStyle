#pragma once

#include <QWidget>

#include <functional>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

namespace fm::ui {

/// 선택한 행의 이름을 글자 칸으로 늘어놓고, 끌기 · 화살표(Shift로 넓히기)로 범위를 고른다.
/// 범위를 어떤 토큰 글자로 쓸지는 제품의 formatter가 정한다(예: TC 형식 [N3-5] · [N-4--2]).
class RangePicker : public QWidget
{
    Q_OBJECT

public:
    /// first · last는 표본 안의 0부터 센 글자 위치, count는 표본 글자 수.
    using Formatter = std::function<QString(int first, int last, int count, bool fromEnd)>;

    explicit RangePicker(QWidget *parent = nullptr);

    /// 표본 이름(코드 포인트 단위로 칸을 나눈다)과 모든 행의 이름 길이(빈 값이 되는 행 수 계산).
    void setSample(const QString &text, const QList<int> &lengths);
    void setFromEnd(bool fromEnd);
    bool fromEnd() const { return m_fromEnd; }
    void setFormatter(Formatter formatter) { m_formatter = std::move(formatter); Q_EMIT changed(); }

    bool hasSelection() const { return m_anchor >= 0 && m_caret >= 0 && !m_chars.isEmpty(); }
    int first() const { return qMin(m_anchor, m_caret); }
    int last() const { return qMax(m_anchor, m_caret); }
    int sampleLength() const { return int(m_chars.size()); }
    /// 고른 범위의 토큰 본문. 고르지 않았거나 formatter가 없으면 빈 문자열.
    QString token() const;
    /// 이 범위가 비게 되는(이름이 짧은) 행 수.
    int emptyRows() const;

    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

Q_SIGNALS:
    void changed();
    void insertRequested();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    int cellAt(const QPoint &point) const;
    int cellWidth() const;
    int cellHeight() const;

    QStringList m_chars;
    QList<int> m_lengths;
    int m_anchor = -1;
    int m_caret = -1;
    bool m_fromEnd = false;
    Formatter m_formatter;
};

/// 이름 변경 토큰 패널: 찾기 칸, 그룹별 토큰 목록과 "이 행 값" 열, 범위 선택기.
/// 항목 · 값은 제품이 공급한다. Enter · 두 번 클릭은 insertRequested(본문, raw, 머묾=Ctrl+Enter)를 낸다.
class TokenPalette : public QWidget
{
    Q_OBJECT

public:
    struct Item
    {
        QString body;   ///< 넣을 토큰 본문
        QString shown;  ///< 목록에 보일 글자 ("[N1-8]")
        QString label;  ///< 설명
        QString group;  ///< 그룹 제목
        bool raw = false;  ///< 괄호 없이 그대로 넣는다("[[")
    };
    using ValueProvider = std::function<QString(const Item &item)>;

    explicit TokenPalette(QWidget *parent = nullptr);

    void setItems(const QList<Item> &items);
    void setValueProvider(ValueProvider provider) { m_values = std::move(provider); }
    /// 공급자로 "이 행 값" 열을 다시 채운다(표본이 바뀌었을 때만 부르면 된다).
    void refreshValues();

    QLineEdit *filterEdit() const { return m_filter; }
    QTreeWidget *tokenTree() const { return m_tree; }
    RangePicker *rangePicker() const { return m_range; }
    QCheckBox *fromEndBox() const { return m_fromEnd; }
    QPushButton *insertButton() const { return m_insert; }
    QLabel *rangeInfo() const { return m_rangeInfo; }

Q_SIGNALS:
    void insertRequested(const QString &body, bool raw, bool stay);

protected:
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    void refill();
    void updateRange();
    void emitItem(const QTreeWidgetItem *item, bool stay);

    QList<Item> m_items;
    ValueProvider m_values;
    QLineEdit *m_filter;
    QTreeWidget *m_tree;
    RangePicker *m_range;
    QCheckBox *m_fromEnd;
    QPushButton *m_insert;
    QLabel *m_rangeInfo;
};

} // namespace fm::ui

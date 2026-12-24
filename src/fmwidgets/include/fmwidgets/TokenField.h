#pragma once

#include <QStringList>
#include <QWidget>

class QLineEdit;

namespace fm::ui {

/// 값 여러 개를 조각으로 늘어놓는 입력 칸 — 만화 정보의 장르 · 태그.
/// 쉼표, 세미콜론, Enter로 조각을 만들고 × 나 Backspace로 뺀다. 폭이 모자라면 줄을 늘린다.
class TokenField : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QStringList tokens READ tokens WRITE setTokens)
    Q_PROPERTY(QString placeholderText READ placeholderText WRITE setPlaceholderText)

public:
    explicit TokenField(QWidget *parent = nullptr);

    QStringList tokens() const { return m_tokens; }
    /// tokensEdited를 내지 않는다.
    void setTokens(const QStringList &tokens);
    /// 조각도 글자도 없을 때만 보인다.
    QString placeholderText() const { return m_placeholder; }
    void setPlaceholderText(const QString &text);
    QLineEdit *editor() const { return m_editor; }
    /// 쓰던 글자를 조각으로 바꾼다. 바뀐 것이 없으면 false.
    bool commitText();

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override;

Q_SIGNALS:
    /// 사용자가 조각을 더하거나 뺐다.
    void tokensEdited(const QStringList &tokens);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    bool event(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct Placement
    {
        QList<QRect> chips;
        QRect editor;
        int height = 0;
    };
    Placement place(int width) const;
    void arrange();
    void refresh();
    void remove(int index);
    void add(const QString &text);
    QRect closeRect(const QRect &chip) const;
    int closeAt(const QPoint &pos) const;

    QStringList m_tokens;
    QString m_placeholder;
    QLineEdit *m_editor;
    QList<QRect> m_chips;
    int m_selected = -1;  // Backspace를 한 번 누르면 고르고, 한 번 더 누르면 뺀다
    int m_hover = -1;
};

} // namespace fm::ui

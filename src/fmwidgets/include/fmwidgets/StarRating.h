#pragma once

#include <QWidget>

namespace fm::ui {

class StarRating final : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int value READ value WRITE setValue USER true)
    Q_PROPERTY(bool readOnly READ isReadOnly WRITE setReadOnly)
    Q_PROPERTY(bool mixed READ isMixed WRITE setMixed)
public:
    explicit StarRating(QWidget *parent = nullptr);
    int value() const { return m_value; }
    bool isReadOnly() const { return m_readOnly; }
    bool isMixed() const { return m_mixed; }
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }
    static void Paint(QPainter *painter, const QRect &rect, int value,
                      const QPalette &palette, bool mixed = false);
public slots:
    void setValue(int value);
    void setReadOnly(bool readOnly);
    void setMixed(bool mixed);
    void clear() { setValue(-1); }
signals:
    void valueEdited(int value);
protected:
    void paintEvent(QPaintEvent *) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *) override;
    void keyPressEvent(QKeyEvent *event) override;
private:
    int starAt(const QPoint &point) const;
    void edit(int value);
    void describe();
    int m_value = -1;
    int m_hover = 0;
    bool m_mixed = false;
    bool m_readOnly = false;
};

} // namespace fm::ui

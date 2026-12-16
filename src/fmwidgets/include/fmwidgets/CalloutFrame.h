#pragma once

#include <QFrame>

namespace fm::ui {

class CalloutFrame : public QFrame
{
    Q_OBJECT
public:
    enum ArrowSide { Left, Right };
    Q_ENUM(ArrowSide)
    explicit CalloutFrame(QWidget *parent = nullptr);
    QWidget *contentWidget() const noexcept { return m_content; }
    void setArrowSide(ArrowSide side);
    void setArrowOffset(int offset);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QWidget *m_content;
    ArrowSide m_side = Left;
    int m_offset = 30;
};

} // namespace fm::ui

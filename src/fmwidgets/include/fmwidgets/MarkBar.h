#pragma once

#include <QColor>
#include <QList>
#include <QPixmap>
#include <QString>
#include <QWidget>

class QLabel;
class QMenu;
class QPainter;
class QPushButton;

namespace fm::style {
class ThemeColors;
}

namespace fm::ui {

/// 색 표시 목록 막대 — 편집기 아래에 번호 색으로 표시한 단어를 칩(높이 24)으로 늘어놓는다. 막대 높이 33, 위쪽 1 px 선.
/// 칩: 번호 색 견본 · 단어(180 px 넘으면 가운데 줄임) · 개수 · ×. 자리가 모자라면 남는 칩을 "+N" 단추의 메뉴로 모은다.
/// 칩 클릭 · Space · Enter는 activated, × · Delete는 removeRequested. 목록은 쓰는 쪽이 setItems()로 다시 넣는다.
class MarkBar : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QString caption READ caption WRITE setCaption)

public:
    struct Item
    {
        QString text;
        qint64 count = -1;  ///< 음수면 아직 세는 중("…")
        int number = 1;     ///< 견본에 쓰는 번호. 0 이하면 번호 없는 견본
        QColor color;
        bool operator==(const Item &) const = default;
    };

    explicit MarkBar(QWidget *parent = nullptr);

    const QList<Item> &items() const noexcept { return m_items; }
    /// 칩 위젯은 다시 쓰므로 activated · removeRequested를 받는 쪽에서 바로 불러도 된다.
    void setItems(const QList<Item> &items);
    QString caption() const;
    void setCaption(const QString &caption);
    /// 자리가 모자라 "+N" 메뉴로 들어간 칩 수
    int hiddenCount() const noexcept { return m_hidden; }

    /// 번호 색 견본(16×16) — 메뉴 아이콘 · 설정 단추도 같은 그림을 쓴다.
    static void paintSwatch(QPainter *painter, const QPointF &topLeft, const QColor &color, int number,
                            const style::ThemeColors &colors);
    static QPixmap swatch(const QColor &color, int number, const style::ThemeColors &colors, qreal devicePixelRatio);
    /// 본문 채움의 불투명도(0–255). 견본도 이 값으로 바탕과 섞는다.
    static constexpr int fillAlpha(bool dark) noexcept { return dark ? 56 : 64; }

    static constexpr int kHeight = 33;
    static constexpr int kChipHeight = 24;
    static constexpr int kSwatchSize = 16;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void activated(int index);
    void removeRequested(int index);
    void clearRequested();

protected:
    void changeEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    class Chip;
    void placeChildren();
    void fillMoreMenu();

    QList<Item> m_items;
    QList<Chip *> m_chips;
    QLabel *m_caption;
    QPushButton *m_more;
    QMenu *m_moreMenu;
    QPushButton *m_clear;
    int m_hidden = 0;
};

} // namespace fm::ui

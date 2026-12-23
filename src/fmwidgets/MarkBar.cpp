#include "fmwidgets/MarkBar.h"

#include <fmstyle/StylePaint.h>
#include <fmstyle/StyleProps.h>
#include <fmstyle/ThemeManager.h>

#include <QAbstractButton>
#include <QApplication>
#include <QEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QTextDocument>
#include <QtMath>

namespace fm::ui {

namespace fs = fm::style;
using T = fs::Token;

namespace {

constexpr int kPadX = 8;
constexpr int kGap = 8;
constexpr int kTop = 5;            // 위쪽 1 px 선 아래로 4
constexpr int kMaxText = 180;
constexpr int kCloseSize = 20;

QColor blend(const QColor &ink, const QColor &back, int alpha)
{
    const double a = alpha / 255.0;
    return QColor::fromRgbF(float(ink.redF() * a + back.redF() * (1 - a)), float(ink.greenF() * a + back.greenF() * (1 - a)),
                            float(ink.blueF() * a + back.blueF() * (1 - a)));
}

} // namespace

// ---------------------------------------------------------------------------------------------
// 칩

class MarkBar::Chip final : public QAbstractButton
{
public:
    Chip(MarkBar *bar, int index)
        : QAbstractButton(bar)
        , m_bar(bar)
        , m_index(index)
    {
        setObjectName(QStringLiteral("markChip%1").arg(index + 1));
        setMouseTracking(true);
        setFocusPolicy(Qt::TabFocus);
        connect(this, &QAbstractButton::clicked, this, [this] { emit m_bar->activated(m_index); });
    }

    void setItem(const Item &item)
    {
        m_item = item;
        m_text = item.text;
        m_text.replace(QLatin1Char('\t'), QLatin1Char(' '));
        m_count = item.count < 0 ? QStringLiteral("…") : QLocale().toString(item.count);
        setAccessibleName(item.count < 0 ? MarkBar::tr("%1 표시, 세는 중").arg(m_text) : MarkBar::tr("%1 표시 %2개").arg(m_text, m_count));
        setAccessibleDescription(MarkBar::tr("누르면 다음 위치로 이동, Delete로 표시 지우기"));
        // 표시한 글자가 태그("<p>")여도 글자 그대로 보인다.
        const QString tip = MarkBar::tr("%1 — %2개\n클릭: 다음 위치 · ×: 표시 지우기").arg(m_text, m_count);
        setToolTip(Qt::mightBeRichText(tip) ? Qt::convertFromPlainText(tip) : tip);
        updateGeometry();
        update();
    }

    QSize sizeHint() const override
    {
        return {kPadX + kSwatchSize + kGap + textWidth() + kGap + advance(m_count) + 4 + kCloseSize + 2, kChipHeight};
    }
    QRect closeRect() const { return {width() - kCloseSize - 2, (height() - kCloseSize) / 2, kCloseSize, kCloseSize}; }

protected:
    void mouseMoveEvent(QMouseEvent *event) override
    {
        setCloseHover(closeRect().contains(event->position().toPoint()));
        if (!m_closePressed)
            QAbstractButton::mouseMoveEvent(event);
    }
    void leaveEvent(QEvent *event) override
    {
        setCloseHover(false);
        QAbstractButton::leaveEvent(event);
    }
    void mousePressEvent(QMouseEvent *event) override
    {
        m_closePressed = event->button() == Qt::LeftButton && closeRect().contains(event->position().toPoint());
        if (!m_closePressed)
            QAbstractButton::mousePressEvent(event);
    }
    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (!std::exchange(m_closePressed, false)) {
            QAbstractButton::mouseReleaseEvent(event);
            return;
        }
        if (event->button() == Qt::LeftButton && closeRect().contains(event->position().toPoint()))
            emit m_bar->removeRequested(m_index);
    }
    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace)
            emit m_bar->removeRequested(m_index);
        else if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
            click();
        else
            QAbstractButton::keyPressEvent(event);
    }
    void paintEvent(QPaintEvent *) override
    {
        const fs::ThemeColors &tc = fs::themeColorsFor(this);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const bool hover = underMouse() && !m_closeHover;
        p.setPen(QPen(hasFocus() ? tc[T::Focus] : tc[T::BtnLine], 1));
        p.setBrush(isDown() ? tc[T::Head] : hover ? tc[T::Alt] : tc[T::Surface]);
        p.drawRoundedRect(QRectF(rect()).adjusted(.5, .5, -.5, -.5), 6, 6);
        paintSwatch(&p, QPointF(kPadX, (height() - kSwatchSize) / 2), m_item.color, m_item.number, tc);
        const int left = kPadX + kSwatchSize + kGap;
        const int words = textWidth();
        p.setFont(font());
        p.setPen(tc[T::Fg]);
        p.drawText(QRect(left, 0, words, height()), Qt::AlignVCenter | Qt::TextSingleLine,
                   fontMetrics().elidedText(m_text, Qt::ElideMiddle, words));
        p.setPen(tc[T::Fg2]);
        p.drawText(QRect(left + words + kGap, 0, advance(m_count), height()), Qt::AlignVCenter | Qt::TextSingleLine, m_count);
        const QRect close = closeRect();
        if (m_closeHover) {
            p.setPen(Qt::NoPen);
            p.setBrush(tc[T::Sel]);
            p.drawRoundedRect(close, 4, 4);
        }
        p.setPen(QPen(m_closeHover ? tc[T::Fg] : tc[T::Fg2], 1.2, Qt::SolidLine, Qt::RoundCap));
        const QPointF at = QRectF(close).center();
        p.drawLine(at + QPointF(-3.5, -3.5), at + QPointF(3.5, 3.5));
        p.drawLine(at + QPointF(-3.5, 3.5), at + QPointF(3.5, -3.5));
    }

private:
    int advance(const QString &text) const { return qCeil(QFontMetricsF(font(), this).horizontalAdvance(text)) + 2; }
    int textWidth() const { return qMin(kMaxText, advance(m_text)); }
    void setCloseHover(bool on)
    {
        if (m_closeHover == on)
            return;
        m_closeHover = on;
        update();
    }

    MarkBar *m_bar;
    Item m_item;
    QString m_text;
    QString m_count;
    int m_index;
    bool m_closeHover = false;
    bool m_closePressed = false;
};

// ---------------------------------------------------------------------------------------------
// 막대

MarkBar::MarkBar(QWidget *parent)
    : QWidget(parent)
    , m_caption(new QLabel(tr("색 표시"), this))
    , m_more(new QPushButton(this))
    , m_moreMenu(new QMenu(m_more))
    , m_clear(new QPushButton(tr("모두 지우기"), this))
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(kHeight);
    setAccessibleName(tr("색 표시 목록"));
    m_more->setObjectName(QStringLiteral("markMore"));
    m_moreMenu->setObjectName(QStringLiteral("markMoreMenu"));
    m_clear->setObjectName(QStringLiteral("markClearAll"));
    m_clear->setFlat(true);
    for (auto *button : {m_more, m_clear}) {
        fs::setSmall(button);
        button->setFocusPolicy(Qt::TabFocus);
    }
    m_more->hide();
    connect(m_moreMenu, &QMenu::aboutToShow, this, &MarkBar::fillMoreMenu);
    connect(m_more, &QPushButton::clicked, this, [this] {
        m_moreMenu->popup(m_more->mapToGlobal(QPoint(0, -m_moreMenu->sizeHint().height())));
    });
    connect(m_clear, &QPushButton::clicked, this, &MarkBar::clearRequested);
    connect(&fs::ThemeManager::instance(), &fs::ThemeManager::changed, this, [this] {
        placeChildren();
        for (auto *chip : std::as_const(m_chips))
            chip->update();
        update();
    });
}

void MarkBar::setItems(const QList<Item> &items)
{
    if (items == m_items)
        return;
    m_items = items;
    bool refocus = false;
    while (m_chips.size() > m_items.size()) {
        auto *chip = m_chips.takeLast();
        refocus = refocus || chip->hasFocus();
        chip->hide();
        chip->deleteLater();
    }
    while (m_chips.size() < m_items.size()) {
        auto *chip = new Chip(this, int(m_chips.size()));
        setTabOrder(m_chips.isEmpty() ? static_cast<QWidget *>(m_caption) : m_chips.last(), chip);
        m_chips.append(chip);
    }
    if (!m_chips.isEmpty()) {
        setTabOrder(m_chips.last(), m_more);
        setTabOrder(m_more, m_clear);
    }
    for (int i = 0; i < m_items.size(); ++i)
        m_chips[i]->setItem(m_items[i]);
    placeChildren();
    if (refocus && !m_chips.isEmpty())
        m_chips[qMax(0, int(m_chips.size()) - 1 - m_hidden)]->setFocus(Qt::OtherFocusReason);
}

QString MarkBar::caption() const { return m_caption->text(); }

void MarkBar::setCaption(const QString &caption)
{
    m_caption->setText(caption);
    placeChildren();
}

void MarkBar::paintSwatch(QPainter *painter, const QPointF &topLeft, const QColor &color, int number, const fs::ThemeColors &colors)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(QPen(color, 1));
    painter->setBrush(blend(color, colors[T::Surface], fillAlpha(colors.isDark())));
    const QRectF box(topLeft, QSizeF(kSwatchSize, kSwatchSize));
    painter->drawRoundedRect(box.adjusted(.5, .5, -.5, -.5), 2, 2);
    if (number > 0) {
        QFont digits = QApplication::font();
        digits.setPixelSize(12);
        digits.setBold(true);
        painter->setFont(digits);
        painter->setPen(colors[T::Fg]);
        painter->drawText(box.adjusted(0, 0, 0, -1), Qt::AlignCenter, QString::number(number));
    }
    painter->restore();
}

QPixmap MarkBar::swatch(const QColor &color, int number, const fs::ThemeColors &colors, qreal devicePixelRatio)
{
    QPixmap map(QSize(kSwatchSize, kSwatchSize) * devicePixelRatio);
    map.setDevicePixelRatio(devicePixelRatio);
    map.fill(Qt::transparent);
    QPainter painter(&map);
    paintSwatch(&painter, {}, color, number, colors);
    return map;
}

QSize MarkBar::sizeHint() const
{
    int width = 2 * kPadX + m_caption->sizeHint().width() + kGap + m_clear->sizeHint().width();
    for (const auto *chip : m_chips)
        width += chip->sizeHint().width() + kGap;
    return {width, kHeight};
}

// 좁은 창에서 편집기의 최소 너비를 키우지 않는다. 모자란 자리는 "+N"과 이름표 숨김으로 줄인다.
QSize MarkBar::minimumSizeHint() const { return {0, kHeight}; }

void MarkBar::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange || event->type() == QEvent::LocaleChange)
        placeChildren();
}

void MarkBar::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    placeChildren();
}

void MarkBar::paintEvent(QPaintEvent *)
{
    const fs::ThemeColors &tc = fs::themeColorsFor(this);
    QPainter p(this);
    p.fillRect(rect(), tc[T::Win]);
    p.fillRect(QRect(0, 0, width(), 1), tc[T::Grid]);
}

void MarkBar::placeChildren()
{
    m_more->setText(QStringLiteral("+%1").arg(qMax(1, int(m_chips.size()))));
    const int moreWidth = m_more->sizeHint().width();
    const int clearWidth = m_clear->sizeHint().width();
    int right = width() - kPadX - clearWidth;
    // 아주 좁으면 "+N"만 남긴다.
    const bool showClear = kPadX + moreWidth + kGap <= right;
    m_clear->setVisible(showClear);
    m_clear->setGeometry(right, kTop, clearWidth, kChipHeight);
    if (!showClear)
        right = width() - kPadX;

    QList<int> widths;
    int total = 0;
    for (const auto *chip : std::as_const(m_chips)) {
        widths.append(chip->sizeHint().width());
        total += widths.last() + kGap;
    }
    const int captionWidth = m_caption->sizeHint().width();
    // 이름표가 칩을 밀어내면 이름표를 먼저 숨긴다. 칩 하나와 "+N"은 남긴다.
    const int first = widths.isEmpty() ? 0 : widths.first() + kGap + moreWidth + kGap;
    const bool showCaption = kPadX + captionWidth + kGap + first <= right;
    m_caption->setVisible(showCaption);
    m_caption->setGeometry(kPadX, kTop, captionWidth, kChipHeight);

    int x = showCaption ? kPadX + captionWidth + kGap : kPadX;
    const bool overflow = x + total > right;
    const int limit = overflow ? right - moreWidth - kGap : right;
    int shown = 0;
    for (int i = 0; i < m_chips.size(); ++i) {
        const bool fits = shown == i && x + widths[i] + (overflow ? kGap : 0) <= limit + (overflow ? kGap : 0);
        if (fits) {
            m_chips[i]->setGeometry(x, kTop, widths[i], kChipHeight);
            x += widths[i] + kGap;
            ++shown;
        }
        m_chips[i]->setVisible(fits);
    }
    m_hidden = int(m_chips.size()) - shown;
    m_more->setVisible(m_hidden > 0);
    if (m_hidden > 0) {
        m_more->setText(QStringLiteral("+%1").arg(m_hidden));
        m_more->setAccessibleName(tr("나머지 표시 %1개").arg(m_hidden));
        m_more->setToolTip(m_more->accessibleName());
        m_more->setGeometry(x, kTop, moreWidth, kChipHeight);
    }
    update();
}

void MarkBar::fillMoreMenu()
{
    m_moreMenu->clear();
    const fs::ThemeColors &tc = fs::themeColorsFor(this);
    for (int i = int(m_items.size()) - m_hidden; i < m_items.size(); ++i) {
        const Item &item = m_items[i];
        QString text = m_moreMenu->fontMetrics().elidedText(item.text, Qt::ElideMiddle, 2 * kMaxText);
        text.replace(QLatin1Char('\t'), QLatin1Char(' ')).replace(QLatin1Char('&'), QStringLiteral("&&"));
        text += QLatin1Char('\t') + (item.count < 0 ? QStringLiteral("…") : QLocale().toString(item.count));
        m_moreMenu->addAction(QIcon(swatch(item.color, item.number, tc, devicePixelRatioF())), text, this, [this, i] { emit activated(i); });
    }
}

} // namespace fm::ui

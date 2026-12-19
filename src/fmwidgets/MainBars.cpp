// 메인 창 막대 — 명령줄 · 기능 키 · 찾기 상자 (01 §1.3 A3 · A5 · A6, 06 §4.13 · §4.15).

#include "fmwidgets/CommandLine.h"
#include "fmwidgets/FindBox.h"
#include "fmwidgets/FunctionKeyBar.h"

#include <fmstyle/Glyphs.h>
#include <fmstyle/StylePaint.h>
#include <fmstyle/StyleProps.h>
#include <fmstyle/ThemeManager.h>
#include <fmstyle/WatercolorChrome.h>

#include <QAction>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QStyleOptionButton>
#include <QStylePainter>

using namespace Qt::StringLiterals;

namespace fm::ui {

using fm::style::Token;

// ---------------------------------------------------------------- CommandLine

CommandLine::CommandLine(QWidget *parent)
    : QWidget(parent)
    , m_prompt(new QLabel(this))
    , m_edit(new QLineEdit(this))
{
    auto *layout = new QHBoxLayout(this);
    layout->setSpacing(8);
    layout->addWidget(m_prompt);
    layout->addWidget(m_edit, 1);
    m_prompt->setTextInteractionFlags(Qt::NoTextInteraction);
    m_edit->setPlaceholderText(u"명령 입력 — Ctrl+↓ 기록"_s);
    m_edit->setAccessibleName(u"명령줄"_s);
    m_edit->installEventFilter(this);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    connect(m_edit, &QLineEdit::returnPressed, this, [this] {
        const QString command = m_edit->text().trimmed();
        if (command.isEmpty())
            return;
        m_history.removeAll(command);
        m_history.prepend(command);
        while (m_history.size() > 50)
            m_history.removeLast();
        m_edit->clear();
        Q_EMIT commandEntered(command);
    });
    connect(&fm::style::ThemeManager::instance(), &fm::style::ThemeManager::changed, this, &CommandLine::applyMetrics);
    connect(&fm::style::ThemeManager::instance(), &fm::style::ThemeManager::fontsChanged, this, &CommandLine::applyMetrics);
    applyMetrics();
}

QString CommandLine::prompt() const
{
    return m_prompt->text();
}

void CommandLine::SetRunning(bool Running) { m_edit->setEnabled(!Running); }

void CommandLine::setPrompt(const QString &path)
{
    const auto Full = path.endsWith(u'>') ? path : path + u'>';
    m_prompt->setToolTip(Full);
    m_prompt->setMaximumWidth(320);
    m_prompt->setText(m_prompt->fontMetrics().elidedText(Full, Qt::ElideMiddle, 320));
}

void CommandLine::applyFonts()
{
    // 설정 › 일반 · 모양의 고정폭 글꼴 · 크기(기본 Cascadia Mono 12)
    const QFont mono = fm::style::monoFont(fm::style::ThemeManager::instance().monoFontPx());
    m_prompt->setFont(mono);
    m_edit->setFont(mono);
}

void CommandLine::applyMetrics()
{
    applyFonts();
    const fm::style::ThemeColors &tc = fm::style::themeColorsFor(this);
    const bool wc = tc.isWatercolor();
    const bool paper = tc.isPaperFluent();
    // 시안1: 34 · 좌우 12 · 틀 없는 입력(바탕 = 줄 바탕) / 시안2: 33 · 좌우 8 · 들어간 입력 25
    // 시안3: 40 · 좌우 8 · 둥근 입력 칸 32(창 바탕 위) — Carbon 시안 .cmd(md 40) 안 입력 .fld(sm 32)
    layout()->setContentsMargins(wc || paper ? 8 : 12, wc ? 0 : paper ? 4 : 1, wc || paper ? 8 : 12, paper ? 4 : 0);
    m_edit->setFrame(wc || paper);
    QPalette palette = m_edit->palette();
    palette.setColor(QPalette::Base, wc || paper ? tc[Token::Field] : tc[Token::Surface]);
    m_edit->setPalette(palette);
    m_edit->setFixedHeight(std::max(wc ? 25 : paper ? 32 : 28, m_edit->fontMetrics().height() + 8));
    QPalette labelPalette = m_prompt->palette();
    labelPalette.setColor(QPalette::WindowText, tc[Token::Fg2]);
    m_prompt->setPalette(labelPalette);
    // A product proxy style may repolish QLabel after the global palette changes.
    // Keep the prompt's semantic foreground when switching schemes at runtime.
    m_prompt->setStyleSheet(QStringLiteral("color: %1;").arg(tc[Token::Fg2].name()));
    setFixedHeight(sizeHint().height());
    update();
}

QSize CommandLine::sizeHint() const
{
    const fm::style::ThemeColors &tc = fm::style::themeColorsFor(this);
    return QSize(480, std::max(tc.isWatercolor() ? 33 : tc.isPaperFluent() ? 40 : 34, m_edit->minimumHeight() + (tc.isPaperFluent() ? 8 : 2)));
}

void CommandLine::paintEvent(QPaintEvent *)
{
    const fm::style::ThemeColors &tc = fm::style::themeColorsFor(this);
    QPainter p(this);
    if (tc.isWatercolor()) {
        p.fillRect(rect(), tc[Token::Win]);
    } else if (tc.isPaperFluent()) {
        p.fillRect(rect(), tc[Token::Win]);
        p.fillRect(QRect(0, 0, width(), 1), tc[Token::Grid]);
    } else {
        p.fillRect(rect(), tc[Token::Surface]);
        p.fillRect(QRect(0, 0, width(), 1), tc[Token::Line]);
    }
}

void CommandLine::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::StyleChange)
        applyMetrics();
}

bool CommandLine::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_edit && event->type() == QEvent::KeyPress) {
        auto *key = static_cast<QKeyEvent *>(event);
        if (key->key() == Qt::Key_Down && (key->modifiers() & Qt::ControlModifier)) {
            showHistory();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void CommandLine::showHistory()
{
    QMenu menu(this);
    if (m_history.isEmpty()) {
        menu.addAction(u"기록 없음"_s)->setEnabled(false);
    } else {
        for (const QString &command : std::as_const(m_history)) {
            QAction *action = menu.addAction(command);
            connect(action, &QAction::triggered, this, [this, command] {
                m_edit->setText(command);
                m_edit->setFocus();
            });
        }
    }
    // 명령줄은 창 아래쪽이므로 위로 편다
    const QSize size = menu.sizeHint();
    menu.exec(m_edit->mapToGlobal(QPoint(0, -size.height())));
}

// ---------------------------------------------------------------- FunctionKeyButton

FunctionKeyButton::FunctionKeyButton(QWidget *parent)
    : FunctionKeyButton(QString(), QString(), parent)
{
}

FunctionKeyButton::FunctionKeyButton(const QString &keys, const QString &text, QWidget *parent)
    : QPushButton(text, parent)
    , m_keys(keys)
{
    setFocusPolicy(Qt::NoFocus);
    setAutoDefault(false);
    setAccessibleName(keys + u' ' + text);
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
}

void FunctionKeyButton::setKeys(const QString &keys)
{
    m_keys = keys;
    update();
}

namespace {
// Carbon 시안 .fkey(종이색): 단추 sm 32, 키 12 px 보조 글자색(.lbl.hlp) · 간격 8 · 이름 본문 15 px, 가운데.
constexpr int kPaperKeyHeight = 32;
constexpr int kPaperKeyGap = 8;
constexpr int kPaperKeyPadX = 8;
QFont paperKeyFont(const QFont &base) { return fm::style::pixelFont(base, 12); }
QFont paperLabelFont(const QFont &base) { return fm::style::pixelFont(base, 15); }
} // namespace

QSize FunctionKeyButton::sizeHint() const
{
    const bool wc = fm::style::themeColorsFor(this).isWatercolor();
    const QFont font = fm::style::pixelFont(this->font(), 12);
    const int textWidth = QFontMetrics(font).horizontalAdvance(text());
    const bool paper = fm::style::themeColorsFor(this).isPaperFluent();
    if (paper) {
        const QFontMetrics label(paperLabelFont(this->font()));
        const int keyWidth = m_keys.isEmpty() ? 0 : QFontMetrics(paperKeyFont(this->font())).horizontalAdvance(m_keys) + kPaperKeyGap;
        return QSize(2 * kPaperKeyPadX + keyWidth + label.horizontalAdvance(text()), std::max(kPaperKeyHeight, label.height() + 8));
    }
    const int keyWidth = wc || paper ? QFontMetrics(fm::style::pixelFont(this->font(), 12, QFont::Bold)).horizontalAdvance(m_keys + u' ')
                                     : fm::style::keyChipSize(m_keys).width() + 8;
    return QSize(12 + keyWidth + textWidth, std::max(wc ? 28 : paper ? 26 : 31, QFontMetrics(font).height() + 6));
}

QSize FunctionKeyButton::minimumSizeHint() const
{
    return QSize(40, sizeHint().height());
}

void FunctionKeyButton::paintEvent(QPaintEvent *)
{
    const fm::style::ThemeColors &tc = fm::style::themeColorsFor(this);
    const bool wc = tc.isWatercolor();
    const QFont font = fm::style::pixelFont(this->font(), 12);
    if (tc.isPaperFluent()) {
        // 시안3 워시 단추(스타일) + Carbon 시안 .fkey 글자: 키 12 px 보조 글자색 · 간격 8 · 이름 본문 15 px, 묶음을 가운데에
        QStylePainter sp(this);
        QStyleOptionButton option;
        initStyleOption(&option);
        option.text.clear();
        sp.drawControl(QStyle::CE_PushButtonBevel, option);
        const QFont keyFont = paperKeyFont(this->font());
        const QFont labelFont = paperLabelFont(this->font());
        const int keyWidth = m_keys.isEmpty() ? 0 : QFontMetrics(keyFont).horizontalAdvance(m_keys);
        const int keySpace = m_keys.isEmpty() ? 0 : keyWidth + kPaperKeyGap;
        const int textWidth = QFontMetrics(labelFont).horizontalAdvance(text());
        const QRect r = rect().adjusted(0, 0, 0, -1);  // 아래 1 px은 그림자
        const int left = r.left() + std::max(kPaperKeyPadX, (r.width() - keySpace - textWidth) / 2);
        if (keyWidth > 0) {
            sp.setPen(isEnabled() ? tc[Token::Fg3] : tc[Token::BtnLine]);
            sp.setFont(keyFont);
            sp.drawText(QRect(left, r.top(), keyWidth, r.height()), Qt::AlignLeft | Qt::AlignVCenter, m_keys);
        }
        const int labelRoom = std::max(0, r.right() - kPaperKeyPadX + 1 - (left + keySpace));
        sp.setFont(labelFont);
        sp.setPen(isEnabled() ? tc[Token::Fg] : tc[Token::Fg3]);
        sp.drawText(QRect(left + keySpace, r.top(), labelRoom, r.height()), Qt::AlignLeft | Qt::AlignVCenter,
                    QFontMetrics(labelFont).elidedText(text(), Qt::ElideRight, labelRoom));
        return;
    }
    if (wc) {
        // 입체 누름 단추 + 굵은 키 + 글자
        QStylePainter sp(this);
        QStyleOptionButton option;
        initStyleOption(&option);
        option.text.clear();
        sp.drawControl(QStyle::CE_PushButtonBevel, option);
        const fm::style::WatercolorChrome &x = fm::style::watercolorChrome(tc.variant());
        const bool hot = isEnabled() && (underMouse() || isDown());
        const QColor color = !isEnabled() ? x.disFg : hot ? x.hoverFg : tc[Token::Fg];
        const QFont boldFont = fm::style::pixelFont(this->font(), 12, QFont::Bold);
        const QString keyText = m_keys + u' ';
        const int keyWidth = QFontMetrics(boldFont).horizontalAdvance(keyText);
        const int textWidth = QFontMetrics(font).horizontalAdvance(text());
        const int shift = isDown() ? 1 : 0;
        const QRect r = rect().translated(shift, shift);
        const int left = r.left() + std::max(6, (r.width() - keyWidth - textWidth) / 2);
        sp.setPen(color);
        sp.setFont(boldFont);
        sp.drawText(QRect(left, r.top(), keyWidth, r.height()), Qt::AlignLeft | Qt::AlignVCenter, keyText);
        sp.setFont(font);
        sp.drawText(QRect(left + keyWidth, r.top(), r.right() - left - keyWidth - 5, r.height()),
                    Qt::AlignLeft | Qt::AlignVCenter,
                    QFontMetrics(font).elidedText(text(), Qt::ElideRight, r.right() - left - keyWidth - 5));
        return;
    }
    // 시안1: 평면 칸, 마우스 올림 --accent-soft, 키 칩 + 간격 8 + 글자(가운데)
    QPainter p(this);
    if (isEnabled() && (underMouse() || isDown()))
        p.fillRect(rect(), tc[Token::AccentSoft]);
    const QSize chip = fm::style::keyChipSize(m_keys);
    const int textWidth = QFontMetrics(font).horizontalAdvance(text());
    const int total = chip.width() + 8 + textWidth;
    const int left = std::max(6, (width() - total) / 2);
    const QRectF chipRect(left, (height() - chip.height()) / 2.0, chip.width(), chip.height());
    fm::style::paintKeyChip(&p, chipRect, m_keys, tc);
    p.setFont(font);
    p.setPen(isEnabled() ? tc[Token::Fg] : tc[Token::Fg3]);
    const int textLeft = int(chipRect.right()) + 8;
    p.drawText(QRect(textLeft, 0, width() - textLeft - 6, height()), Qt::AlignLeft | Qt::AlignVCenter,
               QFontMetrics(font).elidedText(text(), Qt::ElideRight, width() - textLeft - 6));
}

// ---------------------------------------------------------------- FunctionKeyBar

FunctionKeyBar::FunctionKeyBar(QWidget *parent)
    : QWidget(parent)
    , m_layout(new QHBoxLayout(this))
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    connect(&fm::style::ThemeManager::instance(), &fm::style::ThemeManager::changed, this, &FunctionKeyBar::applyMetrics);
    connect(&fm::style::ThemeManager::instance(), &fm::style::ThemeManager::fontsChanged, this, &FunctionKeyBar::applyMetrics);
    applyMetrics();
}

FunctionKeyButton *FunctionKeyBar::addKey(const QString &keys, const QString &text)
{
    auto *button = new FunctionKeyButton(keys, text, this);
    m_layout->addWidget(button, 1);
    m_buttons.append(button);
    button->setFixedHeight(button->sizeHint().height());
    connect(button, &QPushButton::clicked, this, [this, keys] { Q_EMIT triggered(keys); });
    return button;
}

void FunctionKeyBar::applyMetrics()
{
    const fm::style::ThemeColors &tc = fm::style::themeColorsFor(this);
    const bool wc = tc.isWatercolor();
    const bool paper = tc.isPaperFluent();
    // 시안1: 32 · 위 1 px 선 · 칸 사이 1 px 선 / 시안2: 36 · 간격 4 · 안쪽 2 4 6
    // 시안3: 48 · 간격 8 · 안쪽 8, 단추 32 — Carbon 시안 .fbar(md 48 = 8 + 단추 sm 32 + 8) · .fkey
    m_layout->setContentsMargins(wc ? 4 : paper ? 8 : 0, wc ? 2 : paper ? 8 : 1, wc ? 4 : paper ? 8 : 0, wc ? 6 : paper ? 8 : 0);
    m_layout->setSpacing(wc ? 4 : paper ? 8 : 1);
    setFixedHeight(sizeHint().height());
    for (FunctionKeyButton *b : std::as_const(m_buttons)) {
        b->setFixedHeight(b->sizeHint().height());
        b->update();
    }
    update();
}

QSize FunctionKeyBar::sizeHint() const
{
    const fm::style::ThemeColors &tc = fm::style::themeColorsFor(this);
    if (tc.isPaperFluent()) {
        // 안쪽 위아래 8 + 단추 높이(32 또는 이름 글자 + 8)
        const int key = std::max(kPaperKeyHeight, QFontMetrics(paperLabelFont(font())).height() + 8);
        return QSize(720, key + 16);
    }
    const int padding = tc.isWatercolor() ? 8 : 1;
    return QSize(720, std::max(tc.isWatercolor() ? 36 : 32,
                               QFontMetrics(fm::style::pixelFont(font(), 12)).height() + 6 + padding));
}

void FunctionKeyBar::paintEvent(QPaintEvent *)
{
    const fm::style::ThemeColors &tc = fm::style::themeColorsFor(this);
    QPainter p(this);
    if (tc.isPaperFluent()) {
        // 시안3: --foot 바탕 + 위 1 px 구분선, 단추 사이는 간격
        p.fillRect(rect(), tc[Token::Foot]);
        p.fillRect(QRect(0, 0, width(), 1), tc[Token::Line]);
        return;
    }
    p.fillRect(rect(), tc[Token::Win]);
    if (tc.isWatercolor())
        return;
    p.fillRect(QRect(0, 0, width(), 1), tc[Token::Line]);
    // 칸 사이 1 px — 간격 1 px 자리에 선을 칠한다
    for (int i = 1; i < m_buttons.size(); ++i) {
        const QRect r = m_buttons.at(i)->geometry();
        p.fillRect(QRect(r.left() - 1, 1, 1, height() - 1), tc[Token::Line]);
    }
}

void FunctionKeyBar::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::StyleChange)
        applyMetrics();
}

// ---------------------------------------------------------------- FindBox

FindBox::FindBox(QWidget *parent)
    : QLineEdit(parent)
{
    setPlaceholderText(u"현재 폴더에서 찾기   Ctrl+F"_s);
    setAccessibleName(u"현재 폴더에서 찾기"_s);
    setClearButtonEnabled(true);
    setFont(fm::style::pixelFont(font(), 12.5));
    connect(&fm::style::ThemeManager::instance(), &fm::style::ThemeManager::fontsChanged, this, [this] {
        setFont(fm::style::pixelFont(QFont(), 12.5));
    });
    m_icon = addAction(QIcon(), QLineEdit::LeadingPosition);
    connect(&fm::style::ThemeManager::instance(), &fm::style::ThemeManager::changed, this, &FindBox::refreshIcon);
    refreshIcon();
}

QSize FindBox::sizeHint() const
{
    return QSize(300, QLineEdit::sizeHint().height());
}

void FindBox::refreshIcon()
{
    m_icon->setIcon(fm::style::glyphIcon(fm::style::Glyph::Search, fm::style::themeColorsFor(this)[Token::Fg3], 14));
}

void FindBox::changeEvent(QEvent *event)
{
    QLineEdit::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        refreshIcon();
}

} // namespace fm::ui

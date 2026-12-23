#include "fmwidgets/InputIndicator.h"

#include "fmwidgets/WindowChrome.h"

#include <fmstyle/ThemeManager.h>

#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QDoubleValidator>
#include <QInputMethodEvent>
#include <QIntValidator>
#include <QLineEdit>
#include <QPainter>
#include <QPlainTextEdit>
#include <QScopedValueRollback>
#include <QScreen>
#include <QTextCharFormat>
#include <QTextEdit>
#include <QtMath>

#include <private/qlineedit_p.h>
#include <private/qwidgetlinecontrol_p.h>
#include <private/qwidgettextcontrol_p.h>
#include <private/qwidgettextcontrol_p_p.h>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <imm.h>
#endif

#include <cmath>

namespace fm::ui {

namespace {

// 바탕이 되는 글자색: 흰 글자가 읽히는 진한 색에는 흰색, 밝은 색에는 먹색
QColor paperFor(const QColor& Ink)
{
    return Ink.lightness() > 145 ? QColor(0x10, 0x18, 0x20) : QColor(Qt::white);
}

bool editable(const QLineEdit* Line)
{
    return !Line->isReadOnly() && Line->echoMode() == QLineEdit::Normal && Line->inputMask().isEmpty()
        && !qobject_cast<const QIntValidator*>(Line->validator()) && !qobject_cast<const QDoubleValidator*>(Line->validator());
}

// Focus로 들어온 글자를 받는 칸. 대상이 아니면 nullptr.
QWidget* textField(QWidget* Focus)
{
    if (!Focus || !Focus->isEnabled() || !Focus->testAttribute(Qt::WA_InputMethodEnabled))
        return nullptr;
    if (const auto* Combo = qobject_cast<QComboBox*>(Focus))
        Focus = Combo->lineEdit();
    if (auto* Line = qobject_cast<QLineEdit*>(Focus))
        return editable(Line) && !qobject_cast<QAbstractSpinBox*>(Line->parentWidget()) ? Line : nullptr;
    if (auto* Plain = qobject_cast<QPlainTextEdit*>(Focus))
        return Plain->isReadOnly() || Plain->overwriteMode() ? nullptr : Plain;
    if (auto* Rich = qobject_cast<QTextEdit*>(Focus))
        return Rich->isReadOnly() || Rich->overwriteMode() ? nullptr : Rich;
    return nullptr;
}

bool isTitleBar(const QWidget* Widget)
{
    return qobject_cast<const WindowChrome*>(Widget) || Widget->property(InputIndicator::kTitleBarProperty).toBool();
}

} // namespace

// 입력을 받지 않는 작은 창. 네이티브 자식 창과 다른 프로세스의 창 위에도 보이도록 자식 위젯으로 두지 않는다.
class InputIndicator::Badge final : public QWidget
{
public:
    Badge()
        : QWidget(nullptr, Qt::ToolTip | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint | Qt::WindowTransparentForInput
                               | Qt::WindowDoesNotAcceptFocus)
    {
        setObjectName(QStringLiteral("fm.inputIndicator.badge"));
        setAttribute(Qt::WA_ShowWithoutActivating);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_TranslucentBackground);
        setFocusPolicy(Qt::NoFocus);
        setFixedSize(kBadgeSize, kBadgeSize);
    }

    void setContent(const QString& Text, const QColor& Ink)
    {
        if (text_ == Text && ink_ == Ink)
            return;
        text_ = Text;
        ink_ = Ink;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter Painter(this);
        Painter.setRenderHint(QPainter::Antialiasing);
        Painter.setPen(Qt::NoPen);
        Painter.setBrush(ink_);
        Painter.drawRoundedRect(rect(), 3, 3);
        QFont Font = QApplication::font();
        Font.setPixelSize(12);
        Font.setBold(true);
        Painter.setFont(Font);
        Painter.setPen(paperFor(ink_));
        Painter.drawText(rect(), Qt::AlignCenter, text_);
    }

private:
    QString text_;
    QColor ink_;
};

InputIndicator::InputIndicator(QObject* Parent)
    : QObject(Parent)
    , reader_(&InputIndicator::windowsLanguage)
{
    poll_.setInterval(kPollInterval);
    connect(&poll_, &QTimer::timeout, this, [this] { refresh(); });
    pending_.setSingleShot(true);
    pending_.setInterval(0);
    connect(&pending_, &QTimer::timeout, this, [this] { refresh(); });
    connect(qApp, &QApplication::focusChanged, this, &InputIndicator::queueRefresh);
    connect(&style::ThemeManager::instance(), &style::ThemeManager::changed, this, &InputIndicator::queueRefresh);
    qApp->installEventFilter(this);
    queueRefresh();
}

InputIndicator::~InputIndicator()
{
    if (qApp)
        qApp->removeEventFilter(this);
    if (surface_)
        surface_->update();
}

const QWidget* InputIndicator::badge() const
{
    return badge_.get();
}

void InputIndicator::setOptions(const InputIndicatorOptions& Options)
{
    if (options_ == Options)
        return;
    options_ = Options;
    if (surface_)
        surface_->update();
    refresh();
}

void InputIndicator::setLanguageReader(LanguageReader Reader)
{
    reader_ = Reader ? std::move(Reader) : LanguageReader(&InputIndicator::windowsLanguage);
    refresh();
}

QColor InputIndicator::languageColor(InputLanguage Language, bool Dark)
{
    if (Language == InputLanguage::Hangul)
        return Dark ? QColor(0xff, 0xb5, 0x81) : QColor(0xb6, 0x45, 0x12);
    return Dark ? QColor(0x82, 0xd6, 0xff) : QColor(0x09, 0x65, 0xc6);
}

InputLanguage InputIndicator::windowsLanguage(const QWidget* Input)
{
#ifdef Q_OS_WIN
    // 다른 프로세스의 창 안에 놓인 뷰어에서 GetFocus()는 입력을 잃은 뒤에도 자기 창을 답한다. 전경 창의 스레드에 묻는다.
    GUITHREADINFO Info{sizeof(GUITHREADINFO)};
    const HWND Foreground = GetForegroundWindow();
    if (!Foreground || !GetGUIThreadInfo(GetWindowThreadProcessId(Foreground, nullptr), &Info) || !Info.hwndFocus)
        return InputLanguage::Unknown;
    const auto* Owner = QWidget::find(reinterpret_cast<WId>(Info.hwndFocus));
    if (!Owner || (Owner != Input && !Owner->isAncestorOf(Input)))
        return InputLanguage::Unknown;
    if (PRIMARYLANGID(LOWORD(reinterpret_cast<quintptr>(GetKeyboardLayout(0)))) != LANG_KOREAN)
        return InputLanguage::Unknown;
    const HIMC Context = ImmGetContext(Info.hwndFocus);
    if (!Context)
        return InputLanguage::Unknown;
    // 닫힌 IME는 열려 있을 때의 변환 상태를 그대로 답할 수 있다.
    const bool Open = ImmGetOpenStatus(Context);
    DWORD Conversion = 0, Sentence = 0;
    const bool Known = !Open || ImmGetConversionStatus(Context, &Conversion, &Sentence);
    ImmReleaseContext(Info.hwndFocus, Context);
    if (!Known)
        return InputLanguage::Unknown;
    return Open && (Conversion & IME_CMODE_NATIVE) ? InputLanguage::Hangul : InputLanguage::Latin;
#else
    Q_UNUSED(Input);
    return InputLanguage::Unknown;
#endif
}

bool InputIndicator::eventFilter(QObject* Object, QEvent* Event)
{
    switch (Event->type()) {
    case QEvent::Paint:
        return Object == surface_ && !painting_ && paintCaret(surface_, Event);
    case QEvent::InputMethod:
        if (input_ && (Object == input_ || Object == receiver_))
            compose(static_cast<QInputMethodEvent*>(Event));
        break;
    case QEvent::FocusIn:
    case QEvent::FocusOut:
        queueRefresh();
        break;
    case QEvent::Move:
    case QEvent::Resize:
        // 창을 끄는 동안에도 배지가 캐럿을 따라간다.
        if (input_ && badge_ && badge_->isVisible() && Object == input_->window())
            placeBadge();
        else if (input_ && Object == input_)
            queueRefresh();
        break;
    case QEvent::Hide:
    case QEvent::EnabledChange:
    case QEvent::ReadOnlyChange:
        if (Object == QApplication::focusWidget())
            queueRefresh();
        break;
    default:
        break;
    }
    return false;
}

void InputIndicator::queueRefresh()
{
    // Qt와 Windows는 포커스 알림을 보낸 뒤에 포커스 이동을 마친다.
    if (!pending_.isActive())
        pending_.start();
}

void InputIndicator::refresh()
{
    auto* Focus = QApplication::focusWidget();
    auto* Field = options_.enabled ? textField(Focus) : nullptr;
    if (Field != input_ || Focus != receiver_)
        setInput(Field ? Focus : nullptr, Field);
    if (!input_ || options_.language == InputIndicatorOptions::Off) {
        poll_.stop();
        setLanguage(InputLanguage::Unknown);
        return;
    }
    // 한국어 IME는 자판을 바꾸지 않고 한글과 영문을 오가며, 그때 Qt 이벤트가 오지 않는다.
    if (!poll_.isActive())
        poll_.start();
    // 조합 이벤트는 Windows가 새 변환 상태를 알리기 전에 올 수 있다. 한글을 조합하는 동안에는 한글로 본다.
    const auto Live = reader_(input_);
    setLanguage(Live == InputLanguage::Latin && !preedit_.isEmpty() ? InputLanguage::Hangul : Live);
}

void InputIndicator::setInput(QWidget* Receiver, QWidget* Input)
{
    if (surface_)
        surface_->update();
    receiver_ = Receiver;
    if (input_ == Input)
        return;
    input_ = Input;
    auto* Area = qobject_cast<QAbstractScrollArea*>(Input);
    surface_ = Area ? Area->viewport() : Input;
    preedit_.clear();
    language_ = InputLanguage::Unknown;
    if (badge_)
        badge_->hide();
}

void InputIndicator::setLanguage(InputLanguage Language)
{
    if (language_ != Language) {
        language_ = Language;
        if (surface_)
            surface_->update();
    }
    placeBadge();
}

void InputIndicator::compose(QInputMethodEvent* Event)
{
    using Attribute = QInputMethodEvent::Attribute;
    const auto Text = Event->preeditString();
    // 다른 언어의 조합과, 서식만 바꾸는 빈 이벤트(MaskEdit 등)는 그대로 지나간다.
    preedit_ = !Text.isEmpty() && Text.front().script() == QChar::Script_Hangul ? Text : QString();
    if (preedit_.isEmpty()) {
        queueRefresh();
        return;
    }
    refresh();

    const int Size = int(Text.size());
    const bool KeepCaret = options_.composition == InputIndicatorOptions::UnderlineCaret
        || options_.composition == InputIndicatorOptions::Plain;
    QTextCharFormat Format;
    if (options_.composition == InputIndicatorOptions::Block) {
        Format.setBackground(ink());
        Format.setForeground(paperFor(ink()));
    } else if (options_.composition != InputIndicatorOptions::Plain) {
        Format.setUnderlineStyle(QTextCharFormat::SingleUnderline);
        Format.setUnderlineColor(ink());
    }
    QList<Attribute> Next;
    if (options_.composition != InputIndicatorOptions::Plain)
        Next.append(Attribute(QInputMethodEvent::TextFormat, 0, Size, Format));
    Next.append(Attribute(QInputMethodEvent::Cursor, Size, KeepCaret ? 1 : 0, QVariant()));
    for (const auto& Item : Event->attributes()) {
        if (Item.type != QInputMethodEvent::TextFormat && Item.type != QInputMethodEvent::Cursor)
            Next.append(Item);
    }
    // 복사본을 다시 보내면 다른 이벤트 필터가 같은 조합을 두 번 받는다. 이벤트가 가진 목록을 바꿔 그대로 보낸다.
    const_cast<QList<Attribute>&>(Event->attributes()) = Next;
}

InputIndicator::Caret InputIndicator::caret() const
{
    Caret Result;
    if (auto* Line = qobject_cast<QLineEdit*>(input_.data())) {
        const auto* Private = static_cast<const QLineEditPrivate*>(QObjectPrivate::get(Line));
        // cursorRect()는 그리는 자리보다 왼쪽 5, 오른쪽 4, 아래 1만큼 넓다.
        Result.rect = Line->inputMethodQuery(Qt::ImCursorRectangle).toRect().adjusted(5, 0, -4, -1);
        Result.shown = Private->cursorVisible;
        Result.lit = Result.shown && Private->control->cursorBlinkStatus();
        return Result;
    }
    if (auto* Control = input_ ? input_->findChild<QWidgetTextControl*>() : nullptr) {
        int Width = 1;
        if (auto* Plain = qobject_cast<QPlainTextEdit*>(input_.data())) {
            Result.rect = Plain->cursorRect();
            Width = Plain->cursorWidth();
        } else if (auto* Rich = qobject_cast<QTextEdit*>(input_.data())) {
            Result.rect = Rich->cursorRect();
            Width = Rich->cursorWidth();
        }
        Result.rect.setWidth(Width);
        const auto* Popup = QApplication::activePopupWidget();
        Result.shown = input_->hasFocus() && (!Popup || Popup == input_->window());
        Result.lit = static_cast<const QWidgetTextControlPrivate*>(QObjectPrivate::get(Control))->cursorOn;
    }
    return Result;
}

bool InputIndicator::colored() const
{
    return input_ && language_ != InputLanguage::Unknown
        && (options_.language == InputIndicatorOptions::ColorAndTag || options_.language == InputIndicatorOptions::Color);
}

QColor InputIndicator::ink() const
{
    return colored() ? languageColor(language_, style::themeColorsFor(input_).isDark()) : input_->palette().color(QPalette::Text);
}

bool InputIndicator::paintCaret(QWidget* Surface, QEvent* Event)
{
    // 조합 글자를 블록이나 밑줄로만 보일 때는 캐럿이 없다.
    const bool Hidden = !preedit_.isEmpty()
        && (options_.composition == InputIndicatorOptions::Block || options_.composition == InputIndicatorOptions::Underline);
    if (!colored() || Hidden)
        return false;
    {
        const QPointer<QWidget> Alive(Surface);
        const QScopedValueRollback Guard(painting_, true);
        QCoreApplication::sendEvent(Surface, Event);
        if (!Alive)
            return true;
    }
    const Caret Now = caret();
    if (!Now.lit)
        return true;
    // Qt는 바탕을 반전해 캐럿을 그리므로 팔레트로는 색을 바꿀 수 없다. 같은 자리를 같은 방법으로 덮는다(QTextLayout::drawCursor).
    QPainter Painter(Surface);
    const qreal Scale = Painter.deviceTransform().m11();
    if (std::trunc(Scale) == Scale) {
        Painter.fillRect(Now.rect, ink());
    } else {
        QPen Pen(ink(), qRound(Now.rect.width() * Scale), Qt::SolidLine, Qt::FlatCap);
        Pen.setCosmetic(true);
        Painter.setPen(Pen);
        const qreal X = Now.rect.x() + Now.rect.width() / 2.0;
        Painter.drawLine(QPointF(X, Now.rect.y()), QPointF(X, Now.rect.y() + Now.rect.height()));
    }
    // 캐럿이 옮겨 갔을 수 있다. 그리는 중에는 다른 창을 움직이지 않는다.
    if (badge_ && badge_->isVisible())
        queueRefresh();
    return true;
}

void InputIndicator::placeBadge()
{
    const bool Tagged = options_.language == InputIndicatorOptions::ColorAndTag || options_.language == InputIndicatorOptions::Tag;
    const Caret Now = Tagged && input_ && language_ != InputLanguage::Unknown ? caret() : Caret();
    if (!Now.shown || !surface_->isVisible() || !surface_->visibleRegion().intersects(Now.rect)) {
        if (badge_)
            badge_->hide();
        return;
    }
    if (!badge_)
        badge_ = std::make_unique<Badge>();
    badge_->setContent(language_ == InputLanguage::Hangul ? QStringLiteral("가") : QStringLiteral("A"), ink());

    const auto* Window = input_->window();
    const QRect Bounds(Window->mapToGlobal(QPoint(0, 0)), Window->size());
    QRect At = Now.rect.translated(surface_->mapToGlobal(QPoint(0, 0)) - QPoint(0, 0));
    if (!preedit_.isEmpty() && options_.composition == InputIndicatorOptions::Block)
        At.moveLeft(At.left() - input_->fontMetrics().horizontalAdvance(preedit_));
    QPoint Corner(qMax(Bounds.left(), qMin(At.left(), Bounds.left() + Bounds.width() - kBadgeSize)), At.top() - kBadgeSize);
    // 창 밖으로 나가거나 제목 표시줄을 덮으면 캐럿 아래에 둔다. 제목 표시줄 안에 있는 칸은 예외다.
    bool Below = Corner.y() < Bounds.top();
    if (!Below) {
        const auto Top = Corner + QPoint(kBadgeSize / 2, 0);
        for (auto* Under = Window->childAt(Window->mapFromGlobal(Top)); Under && Under != Window && !Below; Under = Under->parentWidget())
            Below = isTitleBar(Under) && !Under->isAncestorOf(input_);
    }
    if (Below)
        Corner.setY(At.top() + At.height());
    if (badge_->pos() != Corner)
        badge_->move(Corner);
    if (!badge_->isVisible())
        badge_->show();
}

} // namespace fm::ui

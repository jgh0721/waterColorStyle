#include "fmwidgets/InputPopup.h"

#include <QEvent>
#include <QGuiApplication>
#include <QInputMethod>
#include <QTimer>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

#include <utility>

namespace fm::ui {

namespace {

constexpr auto kObjectName = "fm.inputPopup";

#ifdef Q_OS_WIN
constexpr auto kWindowProperty = L"fm.inputPopup";

HWND nativeWindow(const QWidget* Widget)
{
    return Widget ? reinterpret_cast<HWND>(Widget->window()->internalWinId()) : nullptr;
}

// 다른 프로세스의 창 안에 놓인 뷰어이면 그 바깥 창이 전경 창이다.
bool inForeground(HWND Window)
{
    const HWND Foreground = GetForegroundWindow();
    return Window && Foreground && GetAncestor(Foreground, GA_ROOT) == GetAncestor(Window, GA_ROOT);
}
#endif

} // namespace

void InputPopup::install(QWidget* Popup)
{
    Q_ASSERT(Popup && Popup->windowType() == Qt::Popup);
    if (!Popup->findChild<QObject*>(QLatin1String(kObjectName), Qt::FindDirectChildrenOnly))
        new InputPopup(Popup);
}

InputPopup::InputPopup(QWidget* Popup)
    : QObject(Popup), popup_(Popup)
{
    setObjectName(QLatin1String(kObjectName));
    Popup->installEventFilter(this);
}

bool InputPopup::returnsFrom(qintptr LParam)
{
#ifdef Q_OS_WIN
    return LParam && GetPropW(reinterpret_cast<HWND>(LParam), kWindowProperty);
#else
    Q_UNUSED(LParam);
    return false;
#endif
}

bool InputPopup::eventFilter(QObject* Object, QEvent* Event)
{
    if (Object != popup_)
        return false;
    switch (Event->type()) {
    case QEvent::Show:
        // 창은 이 이벤트가 끝난 뒤에 뜬다.
        QTimer::singleShot(0, this, &InputPopup::activate);
        break;
    case QEvent::Close:
        // 조합 중인 글자를 칸에 넣은 뒤에 닫는다. 닫는 쪽이 저장할 값을 이때 읽는다.
        // Windows 플러그인은 commit()을 구현하지 않으며, reset()이 조합 중인 글자를 넣고 조합을 끝낸다.
        if (active_)
            QGuiApplication::inputMethod()->reset();
        break;
    case QEvent::Hide:
        release();
        break;
    default:
        break;
    }
    return false;
}

void InputPopup::activate()
{
#ifdef Q_OS_WIN
    if (active_ || !popup_->isVisible() || QGuiApplication::platformName() != QLatin1String("windows"))
        return;
    owner_ = popup_->parentWidget() ? popup_->parentWidget()->window() : nullptr;
    // 그사이 다른 창으로 옮겨 갔으면 빼앗지 않는다.
    if (!inForeground(nativeWindow(owner_)))
        return;
    active_ = true;
    SetPropW(nativeWindow(popup_), kWindowProperty, reinterpret_cast<HANDLE>(1));
    popup_->activateWindow();
#endif
}

void InputPopup::release()
{
#ifdef Q_OS_WIN
    if (!std::exchange(active_, false))
        return;
    // 보통은 Qt가 아래 창의 위젯에 포커스를 돌려주며 창도 활성화한다. 돌려줄 위젯이 없을 때만 직접 한다.
    // 다른 프로그램으로 옮겨 가면서 닫혔으면 그대로 둔다.
    if (owner_ && QGuiApplication::applicationState() == Qt::ApplicationActive && !inForeground(nativeWindow(owner_)))
        owner_->activateWindow();
#endif
}

} // namespace fm::ui

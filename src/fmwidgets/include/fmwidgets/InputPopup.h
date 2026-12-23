#pragma once

#include <QObject>
#include <QPointer>
#include <QWidget>

namespace fm::ui {

/// 글자를 입력하는 Qt::Popup 창이 Windows 키보드 포커스를 직접 받게 한다.
/// Qt는 팝업을 활성화하지 않고 띄우므로 Windows 포커스는 아래 창에 남는다. 키는 Qt가 팝업으로 넘겨주지만 IME 조합은
/// 포커스가 있는 창으로 가기 때문에, 그대로 두면 팝업의 칸에 한글을 입력할 수 없다.
/// 바깥을 누르면 닫히는 동작과 아래 창의 활성 표시(QWidget::isActiveWindow)는 Qt::Popup 그대로다.
class InputPopup final : public QObject
{
public:
    /// Popup(Qt::Popup 창)이 보일 때마다 포커스를 주고, 닫히면 부모 위젯의 창으로 돌려준다.
    /// 같은 창에 여러 번 불러도 한 번만 건다.
    static void install(QWidget* Popup);

    /// WM_ACTIVATE의 LParam(비활성이 된 창)이 install()한 팝업인지. 팝업이 닫혀 돌아온 활성화이면 Qt가 포커스를 이미
    /// 정했으므로, 다른 프로그램에서 돌아왔을 때처럼 포커스를 다시 옮기지 않는다. 다른 프로세스의 팝업에도 답한다.
    static bool returnsFrom(qintptr LParam);

protected:
    bool eventFilter(QObject* Object, QEvent* Event) override;

private:
    explicit InputPopup(QWidget* Popup);
    void activate();
    void release();

    QWidget* popup_;
    QPointer<QWidget> owner_;
    bool active_ = false;
};

} // namespace fm::ui

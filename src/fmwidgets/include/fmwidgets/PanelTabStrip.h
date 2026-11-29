#pragma once

#include <QWidget>

#include <cstdint>

class QHBoxLayout;
class QTabBar;
class QVBoxLayout;
class QToolButton;

namespace fm::style {
enum class Glyph : std::uint8_t;
}

namespace fm::ui {

/// 패널 탭 줄(01 §1.3 A4a · 06 §4.12) — QTabBar + 새 탭 단추 + 아래 선.
/// 시안1: 줄 32 · 탭 28 · 좌우 8 · 새 탭 28 × 28 투명. 시안2: 줄 28 · 탭 23/26 · 좌우 4 · 새 탭 21 × 21 입체.
/// 시안3: 줄 32 · 선택 탭 30 · 비활성 탭 27(채운 탭) · 탭 사이 2 · 새 탭 28 × 27 탭 모양 · 위치 종류 아이콘.
/// 활성 패널의 선택 탭 위 2 px 강조 띠는 스타일이 fmPaneActive로 그린다.
/// 새 탭 단추는 탭 수와 상관없이 마지막 탭 바로 뒤(탭이 넘치면 줄 오른쪽 끝)에 놓인다.
class PanelTabStrip : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(bool paneActive READ isPaneActive WRITE setPaneActive)

public:
    explicit PanelTabStrip(QWidget *parent = nullptr);

    QTabBar *tabBar() const noexcept { return m_tabs; }
    QToolButton *newTabButton() const noexcept { return m_add; }

    bool isPaneActive() const;
    void setPaneActive(bool active);

    /// 탭의 위치 종류 아이콘(네트워크 · 드라이브 · 폴더 등). 탭을 옮겨도 따라가며, 시안3에서만 보이고
    /// 다른 디자인은 글자만 그린다. Glyph::None이면 아이콘 없음.
    void setTabGlyph(int index, fm::style::Glyph glyph);
    fm::style::Glyph tabGlyph(int index) const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

Q_SIGNALS:
    void newTabRequested();
    /// 가운데 단추로 탭을 눌렀다.
    void closeTabRequested(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void applyMetrics();

    QHBoxLayout *m_layout = nullptr;
    QVBoxLayout *m_addBox = nullptr;
    QTabBar *m_tabs = nullptr;
    QToolButton *m_add = nullptr;
};

} // namespace fm::ui

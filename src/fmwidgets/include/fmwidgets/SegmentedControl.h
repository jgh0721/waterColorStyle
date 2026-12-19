#pragma once

#include "fmwidgets/Glyph.h"

#include <QPointer>
#include <QStringList>
#include <QWidget>

class QAbstractButton;
class QAction;
class QButtonGroup;
class QHBoxLayout;
class QMenu;
class QPushButton;
class QToolBar;

namespace fm::ui {

/// 이어 붙인 버튼 가운데 하나를 고르는 세그먼트 컨트롤 (목업의 1줄 · 2줄 · 자동 · 섬네일).
/// 오른쪽 끝에 고르기와 별개인 켜고 끄는 조각(+ 메뉴 ▾ 조각)을 붙일 수 있다(setToggleItem).
class SegmentedControl : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QStringList items READ items WRITE setItems)
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentIndexChanged)
    Q_PROPERTY(Size size READ segmentSize WRITE setSegmentSize)
    Q_PROPERTY(bool expanding READ isExpanding WRITE setExpanding)
    Q_PROPERTY(QStringList itemToolTips READ itemToolTips WRITE setItemToolTips)

public:
    // Qt Designer · uic 호환을 위해 범위 없는 enum.
    /// Mini: 높이 20 · 11.5 px(그래프 축 전환), Small: 26 · 12 px(레코드 전환),
    /// Normal: 창 밀도를 따른다(대화상자 32 · 설정 30 · 메인 창 시안1 30 / 시안2 24).
    /// Compact: 메인 창 주소 줄의 보기 방식(시안1 28 · 12 px · 좌우 10, 시안2 24).
    enum Size { Mini, Small, Normal, Compact };
    Q_ENUM(Size)

    explicit SegmentedControl(QWidget *parent = nullptr);
    explicit SegmentedControl(const QStringList &items, QWidget *parent = nullptr);

    QStringList items() const { return m_items; }
    void setItems(const QStringList &items);

    int currentIndex() const noexcept { return m_current; }
    void setCurrentIndex(int index);

    Size segmentSize() const noexcept { return m_size; }
    void setSegmentSize(Size size);

    /// 조각을 같은 폭으로 늘려 가로를 채운다(다중 이름 변경의 확장자 대소문자).
    bool isExpanding() const noexcept { return m_expanding; }
    void setExpanding(bool expanding);

    QStringList itemToolTips() const { return m_toolTips; }
    void setItemToolTips(const QStringList &toolTips);

    /// 조각마다 아이콘(목업 글리프, 14 px). None이면 글자만. 색은 글자색을 따른다(켜짐 · 워터컬러 포함).
    QList<glyph::Glyph> itemGlyphs() const { return m_glyphs; }
    void setItemGlyphs(const QList<glyph::Glyph> &glyphs);

    int count() const noexcept { return int(m_items.size()); }
    QAbstractButton *button(int index) const;
    /// 고르기 조각 단추들(순서대로) — 대화상자의 탭 순서를 짤 때.
    QList<QAbstractButton *> segmentButtons() const;

    /// 고른 조각에서만 Tab이 멈추고 ←→ · ↑↓로 옮기며 고른다(라디오 묶음과 같은 키보드 동작).
    /// 기본은 꺼짐 — 조각마다 Tab이 멈추던 기존 화면의 탭 순서를 바꾸지 않는다.
    void setSingleTabStop(bool single);
    bool isSingleTabStop() const noexcept { return m_singleTabStop; }

    /// 고르기 조각들 오른쪽에 켜고 끄는 조각 하나를 붙인다(고르기와 별개로 켜짐 · 꺼짐 — 목업의 1줄 · … · 섬네일 ‖ 평면).
    /// 고르기 조각과의 경계는 굵은 구분선이다. menu를 주면 그 오른쪽에 ▾ 조각을 붙이고, ▾ 클릭 · 켜고 끄는 조각
    /// 우클릭 · 두 조각에서 Alt+↓로 메뉴를 켜고 끄는 조각 왼쪽 아래에 연다. ▾ 조각은 체크 상태가 없고, 켜고 끄는
    /// 조각이 켜지면 함께 켜진 모양으로, 메뉴가 열린 동안 눌린 모양으로 그린다. text가 비면 두 조각을 없앤다.
    void setToggleItem(const QString &text, const QString &toolTip = QString(), QMenu *menu = nullptr);
    QAbstractButton *toggleButton() const;
    QAbstractButton *toggleMenuButton() const;
    bool isToggleChecked() const;
    /// 상태 동기화용 — toggleClicked를 내지 않는다.
    void setToggleChecked(bool checked);
    /// 켜고 끄는 조각과 ▾ 조각을 함께.
    void setToggleEnabled(bool enabled);

Q_SIGNALS:
    void currentIndexChanged(int index);
    /// 사용자가 켜고 끄는 조각을 눌렀다. checked는 누른 뒤의 상태다.
    void toggleClicked(bool checked);

protected:
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void rebuild();
    void placeToggle();
    void showToggleMenu();
    void applyLook();
    void refreshIcons();
    void applyTabStops();

    QStringList m_items;
    QStringList m_toolTips;
    QList<glyph::Glyph> m_glyphs;
    int m_current = -1;
    Size m_size = Normal;
    bool m_expanding = false;
    bool m_singleTabStop = false;
    QHBoxLayout *m_layout = nullptr;
    QButtonGroup *m_group = nullptr;
    QPushButton *m_toggle = nullptr;
    QPushButton *m_toggleMenuButton = nullptr;
    QPointer<QMenu> m_toggleMenu;
    QString m_toggleToolTip;
};

/// 도구 막대에 붙은 세그먼트 묶음(시안 .seg) — 동작마다 단추 하나. 칸 사이 간격 없이 붙고 테두리를 늘 그린다
/// (도구 막대의 자동 올림 단추는 마우스를 올리기 전에는 틀이 없고, 막대가 칸마다 2 px 를 띄운다).
/// 동작에 그림이 있으면 그림 + 글자, 없으면 글자만 — 그림을 나중에 달거나 지워도 따라간다.
/// 동작은 도구 막대에서 빼고 단추가 setDefaultAction 으로 켬 · 사용 · 글자 · 도구 설명을 따른다. 묶음 위젯을 막대 끝에 넣어 돌려준다.
QWidget *addToolBarSegments(QToolBar *bar, const QList<QAction *> &actions);

} // namespace fm::ui
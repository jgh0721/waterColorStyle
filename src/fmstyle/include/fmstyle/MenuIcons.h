#pragma once

// 메뉴 아이콘 — 단색 16 × 16, 선 1 px(0.5 격자), 채움 없음, 글자색(시안 12차, 12-19 메뉴 아이콘).
// 그림은 시안 생성기 menu_icons.py 의 사전 I 를 키 · 본문 그대로 옮겼고, HyperCompare 메뉴에만 있는 그림
// (hex · file · folder · git · redo · review · table)은 시안 조각(cp-02 · cp-03 · cp-m-05)의 본문 그대로다.
// 색은 그릴 때 위젯(없으면 앱)의 테마에서 읽는다: 보통 Fg, 사용 안 함 Fg3, 삭제(delete)는 Danger.

#include <QIcon>
#include <QStringList>
#include <QStringView>

class QColor;
class QPainter;
class QRectF;
class QWidget;

namespace fm::style {

/// 액션 동적 속성(키 문자열). fm::ui::Menu 는 이 값이 있으면 메뉴에서만 그 아이콘을 쓴다 —
/// 도구 막대 등 같은 액션의 다른 표시는 액션 아이콘 그대로. 빈 문자열이면 메뉴에서 액션 아이콘을 숨긴다.
inline constexpr char kMenuIconProperty[] = "fm.menuIcon";

/// 키의 메뉴 아이콘. 모르는 키는 빈 아이콘. 그릴 때 테마 색을 읽으므로 디자인 · 라이트 · 다크가 바뀌어도
/// 다시 만들 필요가 없다. 고해상도 화면은 벡터로 그린다(QIcon::paint · scaledPixmap).
QIcon menuIcon(QStringView key, const QWidget *widget = nullptr);

/// 키가 있는가.
bool hasMenuIcon(QStringView key);

/// 모든 키(표 순서).
QStringList menuIconKeys();

/// 키의 그림을 rect 에 color 로 그린다. 모르는 키는 그리지 않는다.
void paintMenuIcon(QPainter *painter, QStringView key, const QRectF &rect, const QColor &color);

} // namespace fm::style

#pragma once

#include <QColor>
#include <QList>
#include <QString>

namespace fm::ui {

/// 이름 변경 마스크 조각의 출처 — 마스크 칸의 토큰 색과 미리보기 새 이름의 부분 색에 같이 쓴다.
/// 계획(마스크 해석 · 평가)은 제품이 하고, 이 라이브러리는 출처별 색과 모양만 정한다.
enum class RenameTone : quint8 {
    Plain,      ///< 마스크의 글자 그대로
    Name,       ///< 이름 · 확장자 토큰 ([N] [E] [N2-5])
    Folder,     ///< 폴더 토큰 ([P] [G])
    Counter,    ///< 번호 ([C])
    Date,       ///< 날짜 · 시각
    Case,       ///< 대소문자 전환 ([U] [L] [F] [n])
    Meta,       ///< 패널 열 값 ([=열|형식])
    Function,   ///< 내장 함수
    String,     ///< 함수 인수의 문자열 · 숫자
    Escape,     ///< 괄호 글자 ([[ ]])
    Replace,    ///< 찾기 · 바꾸기와 앞뒤 붙이기의 결과
    Manual,     ///< 행마다 직접 입력한 이름(기울임)
    Error,      ///< 오류(물결 밑줄)
};

/// 테마(라이트 · 다크 · 디자인)에 맞춘 출처 색. Plain · Manual은 글자색이다.
QColor renameToneColor(RenameTone tone);

/// 색이 다른 이름 조각. 미리보기의 새 이름은 이 조각들을 이어 그린다.
struct RenamePart
{
    QString text;
    RenameTone tone = RenameTone::Plain;
};

} // namespace fm::ui

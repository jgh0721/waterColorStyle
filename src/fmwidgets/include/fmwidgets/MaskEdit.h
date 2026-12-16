#pragma once

#include "fmwidgets/RenameParts.h"

#include <QLineEdit>
#include <QStringList>

class QListWidget;

namespace fm::ui {

/// 이름 변경 마스크 · 찾기 · 바꾸기 입력 칸. 표시 전용이다 — 마스크 해석은 제품이 하고 결과(토큰 구간 ·
/// 오류 구간)를 setSpans로 넘긴다. 토큰 출처별 색, 오류 물결 밑줄, '[' 뒤 자동 완성, 최근 마스크(Ctrl+↑↓)를 맡는다.
/// 색은 QInputMethodEvent 서식으로 칠하므로 한글 조합 중에는 미뤘다가 조합이 끝나면 다시 칠한다.
class MaskEdit : public QLineEdit
{
    Q_OBJECT

public:
    struct Span
    {
        int begin = 0;
        int length = 0;
        RenameTone tone = RenameTone::Plain;  ///< Error는 물결 밑줄
    };
    struct Completion
    {
        QString body;   ///< 괄호 안의 토큰 본문 ("N1-8", "ToUpper([E])")
        QString label;  ///< 설명
        QString group;  ///< 도움말에 보일 그룹 이름
    };

    explicit MaskEdit(QWidget *parent = nullptr);

    void setSpans(const QList<Span> &spans);
    void setTokenBackground(QColor color) { setProperty("fm.tokenBackground", color); setSpans(m_spans); }
    QList<Span> spans() const { return m_spans; }

    /// 짝 없는 '[' 뒤에서 여는 후보. 비우면 자동 완성을 끈다(예: 정규식 찾기).
    void setCompletions(const QList<Completion> &items);
    /// Ctrl+↑ · Ctrl+↓로 고르는 최근 값(가장 최근이 앞).
    void setRecent(const QStringList &recent);

    /// [begin, end)를 text로 바꾼다 — 칸의 실행 취소 기록 한 단계.
    void applyFix(int begin, int end, const QString &text);
    /// 토큰을 커서 자리에 넣는다. 커서가 쓰다 만 '[' 토큰 안이면 그 토큰을 바꾼다. raw는 괄호 없이 그대로("[[").
    void insertToken(const QString &body, bool raw);
    /// 전체를 바꾼다 — 실행 취소 한 단계.
    void replaceAll(const QString &text);

    bool isCompletionVisible() const;
    void openCompletion();
    QListWidget *completionList() const { return m_popup; }

Q_SIGNALS:
    /// 커서가 옮겨졌거나 포커스가 들어왔다 — 함수 서명 같은 설명 줄을 다시 정할 때.
    void hintChanged();

protected:
    bool event(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void inputMethodEvent(QInputMethodEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void scheduleFormats();
    void applyFormats();
    void updateCompletion();
    void acceptCompletion();
    void closeCompletion();
    int openBracket() const;

    QList<Span> m_spans;
    QList<Completion> m_completions;
    QListWidget *m_popup = nullptr;
    QStringList m_recent;
    int m_recentAt = -1;
    int m_activeOpen = -1;
    bool m_composing = false;
    bool m_applying = false;
    bool m_formatsPending = false;
};

} // namespace fm::ui

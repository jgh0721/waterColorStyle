#pragma once

#include <QFrame>
#include <QList>
#include <QStringList>
#include <QMargins>

class QGridLayout;
class QHBoxLayout;
class QLabel;
class QVBoxLayout;

namespace fm::ui {

class Button;

/// 오류 패널 — Carbon 시안 오류 표시 체계(errors-system · SPEC 11): 무엇이(제목) · 왜(설명) · 영향 · 다음 행동(단추) ·
/// 접힌 세부 정보(오류 코드는 여기에만, 한 번에 복사). 놓는 자리마다 세 가지 배치를 쓴다.
///  - Page   ③ 빈 상태 오류 — 목록 · 문서 본문 자리를 대신한다(er-01..03 · er-10..13). 종이 바탕, 여백 32 · 24,
///           그림 32, 제목 16/22 굵게, 설명 본문 · 보조 색(최대 폭 600), 영향 줄, 단추 32, 세부 정보 링크.
///  - Inline ① 알림 띠 — 내용이 남아 작업을 이어 갈 수 있을 때 목록 · 문서 위에(er-04 · er-20 · er-21). --alt 바탕,
///           왼쪽 3 px 심각도 선, 여백 8 · 8 · 8 · 16, 그림 20, 제목 본문 굵게, 설명 12/16, 작은 단추 24, 닫기.
///  - Dialog ④ 대화상자 본문 — 제목 · 그림은 대화상자 머리가, 단추는 바닥 줄이 맡는다(er-04b · er-06). 설명(본문) +
///           보조 설명, 영향 줄, 레이블 | 값 줄(원본 · 대상), 테두리 상자 안의 세부 정보(머리 줄 32 · 복사).
/// 단추는 addAction 순서대로 Tab 순서가 이어지고, 세부 정보 접기 · 펴기는 링크 단추(Space · Enter)다.
class ErrorPanel : public QFrame
{
    Q_OBJECT
    Q_PROPERTY(Placement placement READ placement WRITE setPlacement)
    Q_PROPERTY(Severity severity READ severity WRITE setSeverity)
    Q_PROPERTY(QString title READ title WRITE setTitle)
    Q_PROPERTY(QString description READ description WRITE setDescription)
    Q_PROPERTY(QString impact READ impact WRITE setImpact)
    Q_PROPERTY(bool detailsExpanded READ isDetailsExpanded WRITE setDetailsExpanded NOTIFY detailsToggled)

public:
    // Qt Designer · uic 호환을 위해 범위 없는 enum.
    enum Placement { Page, Inline, Dialog };
    Q_ENUM(Placement)
    /// 그림 · 왼쪽 선 색: Error = --danger, Warning = --warn, Info = --accent(다시 연결 중 등 진행 상태).
    enum Severity { Error, Warning, Info };
    Q_ENUM(Severity)
    /// Page 그림(32, 1.5 px 선 — 시안 조각 그대로). SeverityIcon 은 심각도 원(Inline 그림과 같은 모양).
    enum Icon { SeverityIcon, MissingFolder, MissingFile, Locked, Reconnect, BrokenFile };
    Q_ENUM(Icon)
    /// 단추 역할: Primary = 가장 가능성 높은 회복(.btn.pri), Secondary = 대안(.btn), Ghost = 다시 시도 등(.btn.gh).
    enum ActionRole { Primary, Secondary, Ghost };
    Q_ENUM(ActionRole)

    explicit ErrorPanel(QWidget *parent = nullptr);
    explicit ErrorPanel(Placement placement, QWidget *parent = nullptr);

    Placement placement() const noexcept { return m_placement; }
    void setPlacement(Placement placement);
    Severity severity() const noexcept { return m_severity; }
    void setSeverity(Severity severity);
    Icon icon() const noexcept { return m_icon; }
    void setIcon(Icon icon);

    /// 무엇이 안 됐나 — 대상 이름을 넣은 한 문장. Dialog 배치에서는 보이지 않는다(대화상자 머리 제목).
    QString title() const;
    void setTitle(const QString &title);
    /// 왜 — 사람이 읽는 원인. Page · Inline 은 보조 설명(hint)과 이어 한 단락, Dialog 는 본문 글자색 첫 줄.
    QString description() const { return m_description; }
    void setDescription(const QString &description);
    /// 원인을 보충하는 문장(이동 · 삭제되었을 수 있음 등). Dialog 는 보조 글자색 둘째 줄.
    QString hint() const { return m_hint; }
    void setHint(const QString &hint);
    /// 무엇이 남았나 — 원본 · 진행 상황이 안전한지(초록 확인 그림 + 12/16). 빈 문자열이면 줄을 숨긴다.
    QString impact() const;
    void setImpact(const QString &impact);

    /// 레이블 | 값 줄(Dialog 의 원본 · 대상). 값은 한 줄로 가운데 말줄임하고 전체를 도구 설명으로 보인다.
    void addField(const QString &label, const QString &value);
    void clearFields();

    /// 다음 행동 단추. id 는 actionTriggered 로 돌아오고 단추 objectName 이 비어 있으면 "errorAction.<id>" 가 된다.
    /// Page 는 32, Inline 은 24(작은 단추). Dialog 는 단추 줄을 보이지 않는다 — 대화상자가 바닥 줄에 자기 단추를 둔다.
    Button *addAction(const QString &id, const QString &text, ActionRole role = Secondary);
    Button *action(const QString &id) const;
    QList<Button *> actions() const { return m_actions; }
    void clearActions();
    /// 단추 순서(= Tab 순서)를 id 목록대로 바꾼다 — 상황마다 주 단추를 맨 앞에 둘 때. 목록에 없는 단추는 뒤에 그대로.
    void setActionOrder(const QStringList &ids);
    /// 첫 Primary 단추(없으면 첫 단추)에 키보드 포커스를 준다. 목록 자리를 대신할 때 키보드로 바로 회복하도록.
    bool focusPrimaryAction(Qt::FocusReason reason = Qt::OtherFocusReason);

    /// 세부 정보: summary = 접힌 줄에 보이는 짧은 코드(예: "path-not-found · win32:3"), text = 펼친 상자 · 복사 내용
    /// (오류 코드 · Windows 오류 · 경로 · 공급자). 둘 다 비면 세부 정보 줄을 숨긴다.
    void setDetails(const QString &summary, const QString &text);
    QString detailsSummary() const { return m_summary; }
    QString detailsText() const { return m_detailText; }
    bool isDetailsExpanded() const noexcept { return m_expanded; }
    void setDetailsExpanded(bool expanded);
    /// 세부 정보 전체(요약 줄이 본문에 없으면 맨 위에 더해)를 클립보드에 넣는다 — 복사 단추와 같다.
    void copyDetails();

    /// Inline: 오른쪽 위 닫기 단추(.btn.gh.ico.xs). 누르면 closeRequested — 숨기기는 받는 쪽이 정한다.
    bool isClosable() const noexcept { return m_closable; }
    void setClosable(bool closable);
    /// Inline 넓은 배치(er-20 · er-21 비교 창): 단추 · 세부 정보 줄을 글 오른쪽에 한 줄로. 기본은 글 아래(er-04).
    void setActionsAtEnd(bool atEnd);
    bool actionsAtEnd() const noexcept { return m_actionsAtEnd; }
    /// 1 px 구분선(--grid)을 그릴 가장자리. 기본 Page · Inline = 위, Dialog = 없음. 비교 창 띠는 아래.
    void setEdgeLines(Qt::Edges edges);
    Qt::Edges edgeLines() const noexcept { return m_edges; }
    /// Page 안쪽 여백 — 기본 32 · 24 · 32 · 24(파일 패널). 편집기 · 뷰어 문서 자리는 32 사방.
    void setPagePadding(const QMargins &padding);
    QMargins pagePadding() const noexcept { return m_pagePadding; }

Q_SIGNALS:
    void actionTriggered(const QString &id);
    void closeRequested();
    void detailsToggled(bool expanded);
    void detailsCopied(const QString &text);

protected:
    void paintEvent(QPaintEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void build();
    void relayout();
    void applyFonts();
    void applyColors();
    void refreshTexts();
    void refreshDetails();

    Placement m_placement = Page;
    Severity m_severity = Error;
    Icon m_icon = SeverityIcon;
    QString m_titleText;    // 원문(보이는 글은 경로 구분자 뒤에 U+200B)
    QString m_impactText;
    QString m_description;
    QString m_hint;
    QString m_summary;
    QString m_detailText;
    bool m_expanded = false;
    bool m_closable = false;
    bool m_actionsAtEnd = false;
    bool m_applying = false;
    Qt::Edges m_edges = Qt::TopEdge;
    QMargins m_pagePadding{32, 24, 32, 24};

    QWidget *m_iconSlot = nullptr;
    QWidget *m_textBlock = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_body = nullptr;
    QLabel *m_hintLabel = nullptr;
    QWidget *m_impactRow = nullptr;
    QWidget *m_impactIcon = nullptr;
    QLabel *m_impact = nullptr;
    QWidget *m_fields = nullptr;
    QGridLayout *m_fieldGrid = nullptr;
    QWidget *m_actionRow = nullptr;
    QHBoxLayout *m_actionLayout = nullptr;
    QWidget *m_detailRow = nullptr;
    QHBoxLayout *m_detailRowLayout = nullptr;
    Button *m_toggle = nullptr;
    QLabel *m_summaryLabel = nullptr;
    Button *m_copy = nullptr;
    QFrame *m_detailBox = nullptr;
    QLabel *m_detailBody = nullptr;
    Button *m_close = nullptr;
    QList<Button *> m_actions;
};

} // namespace fm::ui

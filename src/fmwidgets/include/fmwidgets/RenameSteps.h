#pragma once

#include "fmwidgets/RenameParts.h"

#include <QWidget>

namespace fm::ui {

/// 다중 이름 변경의 작은 표식. 규칙 카드의 제목 띠와 적용 순서 줄이 같은 모양을 쓴다.
/// - Step: 강조색 원 안의 단계 번호("2")
/// - Manual: 테두리만 있는 원(직접 입력 단계, "✎")
/// - Token: 출처 색 글자 · 옅은 같은 색 바탕의 고정폭 칩("[C]") — 마스크 칸의 토큰 색과 같다.
class RenameBadge : public QWidget
{
    Q_OBJECT

public:
    enum class Kind : quint8 { Step, Manual, Token };

    explicit RenameBadge(QWidget *parent = nullptr);
    RenameBadge(Kind kind, const QString &text, QWidget *parent = nullptr);
    RenameBadge(const QString &token, RenameTone tone, QWidget *parent = nullptr);

    Kind kind() const noexcept { return m_kind; }
    QString text() const { return m_text; }
    RenameTone tone() const noexcept { return m_tone; }
    void setBadge(Kind kind, const QString &text, RenameTone tone = RenameTone::Plain);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

    /// 적용 순서 줄도 같은 모양을 그린다.
    static QSize badgeSize(Kind kind, const QString &text, const QFont &base);
    static void paintBadge(QPainter &painter, const QRect &rect, Kind kind, const QString &text, RenameTone tone,
                           const QFont &base, const QWidget *widget);

protected:
    void paintEvent(QPaintEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    Kind m_kind = Kind::Step;
    QString m_text;
    RenameTone m_tone = RenameTone::Plain;
};

/// 적용 순서 줄 — 알약 바탕(--alt · --grid 테두리) 안에 머리말("적용 순서")과 단계들을 › 로 잇는다.
/// 마스크 라벨 오른쪽 같은 줄에 두고, 단계 번호는 규칙 카드의 배지와 같은 모양이다.
class RenameStepStrip : public QWidget
{
    Q_OBJECT

public:
    struct Step
    {
        QString badge;
        QString text;
        bool manual = false;
    };

    explicit RenameStepStrip(QWidget *parent = nullptr);

    QString lead() const { return m_lead; }
    void setLead(const QString &lead);
    QList<Step> steps() const { return m_steps; }
    void setSteps(const QList<Step> &steps);
    /// 읽기용 글 — "적용 순서: 1 마스크 › 2 찾기·바꾸기 …". 접근성 이름으로도 쓴다.
    QString text() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    QFont textFont() const;
    void refresh();

    QString m_lead;
    QList<Step> m_steps;
};

} // namespace fm::ui

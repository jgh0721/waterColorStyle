#pragma once

#include <QSpinBox>

#include <optional>

namespace fm::ui {

/// 초 단위 시간 보정 입력. "+9:00" · "-0:00:30" · "+1d"로 보이고 그렇게 입력한다(값은 초, 숫자만 쓰면 시간).
/// 다중 이름 변경의 날짜 보정(카메라 시계 · 시간대 맞추기)에 쓴다.
class OffsetSpinBox : public QSpinBox
{
public:
    explicit OffsetSpinBox(QWidget *parent = nullptr);

    static QString formatOffset(int seconds);
    /// 해석할 수 없으면 nullopt.
    static std::optional<int> parseOffset(const QString &text);

protected:
    QString textFromValue(int value) const override;
    int valueFromText(const QString &text) const override;
    QValidator::State validate(QString &text, int &position) const override;
};

} // namespace fm::ui

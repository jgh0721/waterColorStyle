#include "fmwidgets/OffsetSpinBox.h"

#include <QRegularExpression>

namespace fm::ui {

OffsetSpinBox::OffsetSpinBox(QWidget *parent)
    : QSpinBox(parent)
{
    setRange(-864000, 864000);  // ±10일
    setSingleStep(60);
    setAccelerated(true);
    setToolTip(tr("날짜 보정: ±시:분, ±시:분:초 또는 ±일d (예: +9:00, -0:00:30, +1d)"));
}

QString OffsetSpinBox::formatOffset(int seconds)
{
    if (seconds == 0)
        return QStringLiteral("0");
    const QChar sign = seconds < 0 ? u'-' : u'+';
    const qint64 value = qAbs(qint64(seconds));
    if (value % 86400 == 0)
        return QStringLiteral("%1%2d").arg(sign).arg(value / 86400);
    const qint64 hours = value / 3600, minutes = value % 3600 / 60, rest = value % 60;
    if (rest)
        return QStringLiteral("%1%2:%3:%4").arg(sign).arg(hours).arg(minutes, 2, 10, QChar(u'0')).arg(rest, 2, 10, QChar(u'0'));
    return QStringLiteral("%1%2:%3").arg(sign).arg(hours).arg(minutes, 2, 10, QChar(u'0'));
}

std::optional<int> OffsetSpinBox::parseOffset(const QString &raw)
{
    const QString text = raw.trimmed();
    if (text == QStringLiteral("0"))
        return 0;
    static const QRegularExpression days(QStringLiteral("^([+-]?)(\\d{1,2})d$"));
    static const QRegularExpression clock(QStringLiteral("^([+-]?)(\\d{1,3})(?::(\\d{1,2}))?(?::(\\d{1,2}))?$"));
    if (const auto m = days.match(text); m.hasMatch()) {
        const int value = m.captured(2).toInt() * 86400;
        return m.captured(1) == QStringLiteral("-") ? -value : value;
    }
    if (const auto m = clock.match(text); m.hasMatch()) {
        const int minutes = m.captured(3).toInt(), rest = m.captured(4).toInt();
        if (minutes > 59 || rest > 59)
            return std::nullopt;
        const int value = m.captured(2).toInt() * 3600 + minutes * 60 + rest;
        return m.captured(1) == QStringLiteral("-") ? -value : value;
    }
    return std::nullopt;
}

QString OffsetSpinBox::textFromValue(int value) const
{
    return formatOffset(value);
}

int OffsetSpinBox::valueFromText(const QString &text) const
{
    return parseOffset(text).value_or(value());
}

QValidator::State OffsetSpinBox::validate(QString &text, int &) const
{
    if (const auto value = parseOffset(text))
        return *value >= minimum() && *value <= maximum() ? QValidator::Acceptable : QValidator::Invalid;
    static const QRegularExpression partial(QStringLiteral("^[+-]?\\d{0,3}(:\\d{0,2}){0,2}$|^[+-]?\\d{0,2}d?$"));
    return partial.match(text.trimmed()).hasMatch() ? QValidator::Intermediate : QValidator::Invalid;
}

} // namespace fm::ui

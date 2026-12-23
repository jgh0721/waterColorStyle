#pragma once

#include <QColor>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QWidget>

#include <functional>
#include <memory>

class QInputMethodEvent;

namespace fm::ui {

enum class InputLanguage { Unknown, Latin, Hangul };

struct InputIndicatorOptions
{
    enum Composition { UnderlineCaret = 1, Block, Underline, Plain };
    enum Language { ColorAndTag = 1, Color, Tag, Off };

    bool enabled = true;
    int composition = UnderlineCaret;  ///< 한글 조합 중인 글자의 모양
    int language = ColorAndTag;        ///< 한영 표시
    bool operator==(const InputIndicatorOptions&) const = default;
};

/// 입력 표시 — 키보드 입력을 받는 글자 칸 하나에 한글 · 영문 색 캐럿, 가/A 배지, 한글 조합 모양을 보인다.
/// QApplication에 이벤트 필터 하나만 걸므로 프로그램이 시작할 때 한 번 만들면 되고 칸마다 코드를 넣지 않는다.
/// 대상은 QLineEdit(콤보 상자의 입력 칸 포함) · QPlainTextEdit · QTextEdit이다. 암호 · 읽기 전용 · 입력 마스크 · 숫자 칸은 뺀다.
/// 한국어 자판이 아니면 아무것도 바꾸지 않는다.
class InputIndicator final : public QObject
{
public:
    using LanguageReader = std::function<InputLanguage(const QWidget* Input)>;

    explicit InputIndicator(QObject* Parent = nullptr);
    ~InputIndicator() override;

    const InputIndicatorOptions& options() const noexcept { return options_; }
    void setOptions(const InputIndicatorOptions& Options);

    /// 지금 표시하는 칸. 없으면 nullptr.
    QWidget* input() const { return input_; }
    InputLanguage language() const noexcept { return language_; }
    /// 배지 창. 처음 보일 때 만든다.
    const QWidget* badge() const;

    /// 한영 상태를 읽는 함수를 바꾼다(시험용). 비우면 Windows 상태를 읽는다.
    void setLanguageReader(LanguageReader Reader);
    /// Input이 키보드 입력을 받는 한국어 자판의 상태. 그 밖에는 Unknown.
    static InputLanguage windowsLanguage(const QWidget* Input);
    static QColor languageColor(InputLanguage Language, bool Dark);

    static constexpr int kBadgeSize = 16;
    static constexpr int kPollInterval = 150;
    /// 창 안에 직접 그린 제목 표시줄에 true로 둔다. 배지가 덮지 않는다.
    static constexpr auto kTitleBarProperty = "fm.titleBar";

protected:
    bool eventFilter(QObject* Object, QEvent* Event) override;

private:
    class Badge;
    struct Caret
    {
        QRect rect;            ///< surface_ 좌표
        bool shown = false;    ///< 칸이 캐럿을 보이는 상태
        bool lit = false;      ///< 깜박임에서 켜진 때
    };

    void queueRefresh();
    void refresh();
    void setInput(QWidget* Receiver, QWidget* Input);
    void setLanguage(InputLanguage Language);
    void compose(QInputMethodEvent* Event);
    bool paintCaret(QWidget* Surface, QEvent* Event);
    void placeBadge();
    Caret caret() const;
    QColor ink() const;
    bool colored() const;

    InputIndicatorOptions options_;
    LanguageReader reader_;
    QPointer<QWidget> receiver_;  ///< 포커스를 가진 위젯(콤보 상자일 수 있다)
    QPointer<QWidget> input_;
    QPointer<QWidget> surface_;   ///< 캐럿을 그리는 위젯(여러 줄 칸은 viewport)
    InputLanguage language_ = InputLanguage::Unknown;
    QString preedit_;             ///< 조합 중인 한글
    std::unique_ptr<Badge> badge_;
    QTimer poll_;
    QTimer pending_;
    bool painting_ = false;
};

} // namespace fm::ui

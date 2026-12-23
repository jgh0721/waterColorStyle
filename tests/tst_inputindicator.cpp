#include <fmstyle/ThemeManager.h>
#include <fmwidgets/InputIndicator.h>

#include <QApplication>
#include <QComboBox>
#include <QImage>
#include <QIntValidator>
#include <QInputMethodEvent>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QScreen>
#include <QSpinBox>
#include <QTest>
#include <QTextBlock>
#include <QTextCharFormat>
#include <QTextEdit>
#include <QTextLayout>
#include <QVBoxLayout>

#include <private/qlineedit_p.h>
#include <private/qwidgetlinecontrol_p.h>

using fm::ui::InputIndicator;
using fm::ui::InputIndicatorOptions;
using fm::ui::InputLanguage;

class InputIndicatorTests final : public QObject
{
    Q_OBJECT

    // Counts the input method events that reach the application, like the other filters of a product.
    struct Counter final : QObject
    {
        int events_ = 0;
        bool eventFilter(QObject*, QEvent* Event) override
        {
            events_ += Event->type() == QEvent::InputMethod;
            return false;
        }
    };

    struct Form final : QWidget
    {
        QVBoxLayout* column_ = new QVBoxLayout(this);
        explicit Form() { resize(320, 200); }
        template<class T> T* Add(T* Field)
        {
            column_->addWidget(Field);
            return Field;
        }
        void Start(QWidget* Focus)
        {
            show();
            QVERIFY(QTest::qWaitForWindowExposed(this));
            activateWindow();
            Focus->setFocus();
            QTRY_COMPARE(QApplication::focusWidget(), Focus);
            QTest::qWait(20);
        }
    };

    static QImage Shot(const QWidget& Window) { return Window.screen()->grabWindow(Window.winId()).toImage(); }
    static bool Contains(const QImage& Image, const QColor& Color)
    {
        for (int Y = 0; Y < Image.height(); ++Y)
            for (int X = 0; X < Image.width(); ++X)
                if (Image.pixel(X, Y) == Color.rgb())
                    return true;
        return false;
    }
    static QList<QInputMethodEvent::Attribute> SystemAttributes(int Size)
    {
        QTextCharFormat Dash;
        Dash.setUnderlineStyle(QTextCharFormat::DashUnderline);
        return {{QInputMethodEvent::TextFormat, 0, Size, Dash}, {QInputMethodEvent::Cursor, Size, 1, QVariant()}};
    }
    static void Preedit(QWidget* Target, const QString& Text)
    {
        QInputMethodEvent Event(Text, Text.isEmpty() ? QList<QInputMethodEvent::Attribute>() : SystemAttributes(int(Text.size())));
        QCoreApplication::sendEvent(Target, &Event);
    }
    static QList<QTextLayout::FormatRange> Formats(QLineEdit* Line)
    {
        return static_cast<QLineEditPrivate*>(QObjectPrivate::get(Line))->control->textLayout()->formats();
    }
    static QColor Ink(InputLanguage Language)
    {
        return InputIndicator::languageColor(Language, fm::style::ThemeManager::instance().colors().isDark());
    }

    int flash_ = 0;

private slots:
    void initTestCase()
    {
        fm::style::ThemeManager::instance().install(*qApp);
        flash_ = QApplication::cursorFlashTime();
        QApplication::setCursorFlashTime(0);
    }
    void cleanupTestCase() { QApplication::setCursorFlashTime(flash_); }

    void caretColorFollowsLanguage_data()
    {
        QTest::addColumn<int>("kind");
        QTest::newRow("QLineEdit") << 0;
        QTest::newRow("QComboBox") << 1;
        QTest::newRow("QPlainTextEdit") << 2;
        QTest::newRow("QTextEdit") << 3;
    }
    void caretColorFollowsLanguage()
    {
        QFETCH(int, kind);
        InputIndicator Indicator;
        auto Language = InputLanguage::Hangul;
        Indicator.setLanguageReader([&](const QWidget*) { return Language; });
        Form Window;
        QWidget* Focus = nullptr;
        if (kind == 0) Focus = Window.Add(new QLineEdit("ab"));
        if (kind == 1) { auto* Combo = Window.Add(new QComboBox); Combo->setEditable(true); Combo->setEditText("ab"); Focus = Combo; }
        if (kind == 2) Focus = Window.Add(new QPlainTextEdit("ab"));
        if (kind == 3) Focus = Window.Add(new QTextEdit("ab"));
        Window.Start(Focus);
        QTRY_COMPARE(Indicator.language(), InputLanguage::Hangul);
        QTest::qWait(30);
        QVERIFY(Contains(Shot(Window), Ink(InputLanguage::Hangul)));
        QVERIFY(!Contains(Shot(Window), Ink(InputLanguage::Latin)));

        Language = InputLanguage::Latin;
        QTRY_COMPARE(Indicator.language(), InputLanguage::Latin);
        QTest::qWait(30);
        QVERIFY(Contains(Shot(Window), Ink(InputLanguage::Latin)));
        QVERIFY(!Contains(Shot(Window), Ink(InputLanguage::Hangul)));

        // Not a Korean keyboard: nothing changes and no badge is shown.
        Language = InputLanguage::Unknown;
        QTRY_COMPARE(Indicator.language(), InputLanguage::Unknown);
        QTest::qWait(30);
        const auto Plain = Shot(Window);
        QVERIFY(!Contains(Plain, Ink(InputLanguage::Latin)) && !Contains(Plain, Ink(InputLanguage::Hangul)));
        QVERIFY(!Indicator.badge()->isVisible());
    }

    void optionsApplyAtOnce()
    {
        InputIndicator Indicator;
        Indicator.setLanguageReader([](const QWidget*) { return InputLanguage::Latin; });
        Form Window;
        auto* Line = Window.Add(new QLineEdit("ab"));
        Window.Start(Line);
        const auto Colored = [&] { QTest::qWait(30); return Contains(Shot(Window), Ink(InputLanguage::Latin)); };
        const auto Tagged = [&] { return Indicator.badge() && Indicator.badge()->isVisible(); };
        for (const auto Mode : {InputIndicatorOptions::ColorAndTag, InputIndicatorOptions::Color, InputIndicatorOptions::Tag, InputIndicatorOptions::Off}) {
            auto Options = Indicator.options();
            Options.language = Mode;
            Indicator.setOptions(Options);
            QCOMPARE(Colored(), Mode == InputIndicatorOptions::ColorAndTag || Mode == InputIndicatorOptions::Color);
            QCOMPARE(Tagged(), Mode == InputIndicatorOptions::ColorAndTag || Mode == InputIndicatorOptions::Tag);
        }
        Indicator.setOptions({});
        QVERIFY(Colored() && Tagged());
        Indicator.setOptions({.enabled = false});
        QVERIFY(!Colored() && !Tagged());
        QVERIFY(!Indicator.input());
    }

    void blinkIsKept()
    {
        QApplication::setCursorFlashTime(240);
        const auto Restore = qScopeGuard([] { QApplication::setCursorFlashTime(0); });
        InputIndicator Indicator;
        Indicator.setLanguageReader([](const QWidget*) { return InputLanguage::Hangul; });
        Form Window;
        Window.Start(Window.Add(new QLineEdit("ab")));
        QTRY_COMPARE(Indicator.language(), InputLanguage::Hangul);
        int Lit = 0, Dark = 0;
        for (int I = 0; I < 30; ++I) {
            QTest::qWait(23);
            ++(Contains(Shot(Window), Ink(InputLanguage::Hangul)) ? Lit : Dark);
        }
        QVERIFY2(Lit >= 8 && Dark >= 8, qPrintable(QString("%1/%2").arg(Lit).arg(Dark)));
    }

    void skippedFields()
    {
        InputIndicator Indicator;
        Indicator.setLanguageReader([](const QWidget*) { return InputLanguage::Hangul; });
        Form Window;
        auto* Password = Window.Add(new QLineEdit("ab"));
        Password->setEchoMode(QLineEdit::Password);
        auto* Fixed = Window.Add(new QLineEdit("ab"));
        Fixed->setReadOnly(true);
        auto* Masked = Window.Add(new QLineEdit);
        Masked->setInputMask("00:00");
        auto* Number = Window.Add(new QLineEdit("12"));
        Number->setValidator(new QIntValidator(0, 99, Number));
        auto* Spin = Window.Add(new QSpinBox);
        auto* View = Window.Add(new QPlainTextEdit("ab"));
        View->setReadOnly(true);
        auto* Plain = Window.Add(new QLineEdit("ab"));
        Window.Start(Plain);
        QTRY_VERIFY(Indicator.badge() && Indicator.badge()->isVisible());
        for (QWidget* Field : QList<QWidget*>{Password, Fixed, Masked, Number, Spin, View}) {
            Field->setFocus();
            QTRY_COMPARE(QApplication::focusWidget(), Field);
            QTRY_VERIFY(!Indicator.input());
            QVERIFY(!Indicator.badge()->isVisible());
            QVERIFY(!Contains(Shot(Window), Ink(InputLanguage::Hangul)));
            Plain->setFocus();
            QTRY_COMPARE(Indicator.input(), Plain);
            QTRY_VERIFY(Indicator.badge()->isVisible());
        }
        // The state can change while the field keeps the focus.
        Plain->setReadOnly(true);
        QTRY_VERIFY(!Indicator.input() && !Indicator.badge()->isVisible());
        Plain->setReadOnly(false);
        QTRY_COMPARE(Indicator.input(), Plain);
        delete Plain;
        QTRY_VERIFY(!Indicator.badge()->isVisible());
    }

    void compositionStyles()
    {
        Counter Seen;
        qApp->installEventFilter(&Seen);
        InputIndicator Indicator;
        Indicator.setLanguageReader([](const QWidget*) { return InputLanguage::Latin; });
        Form Window;
        auto* Line = Window.Add(new QLineEdit("ab"));
        Window.Start(Line);
        const QColor Korean = Ink(InputLanguage::Hangul);
        for (int Style = InputIndicatorOptions::UnderlineCaret; Style <= InputIndicatorOptions::Plain; ++Style) {
            Indicator.setOptions({.composition = Style});
            Seen.events_ = 0;
            Preedit(Line, QStringLiteral("한"));
            QCOMPARE(Seen.events_, 1);
            // The composition itself says Hangul even before the live state does.
            QCOMPARE(Indicator.language(), InputLanguage::Hangul);
            const auto Ranges = Formats(Line);
            QCOMPARE(Ranges.size(), Style == InputIndicatorOptions::Plain ? 0 : 1);
            if (!Ranges.isEmpty()) {
                QCOMPARE(Ranges.first().start, 2);
                QCOMPARE(Ranges.first().length, 1);
                const auto Format = Ranges.first().format;
                if (Style == InputIndicatorOptions::Block) {
                    QCOMPARE(Format.background().color(), Korean);
                } else {
                    QCOMPARE(Format.underlineStyle(), QTextCharFormat::SingleUnderline);
                    QCOMPARE(Format.underlineColor(), Korean);
                }
            }
            QTest::qWait(20);
            const auto Caret = Line->inputMethodQuery(Qt::ImCursorRectangle).toRect().adjusted(5, 0, -4, -1);
            const auto Image = Line->grab().toImage();
            const bool Lit = QColor(Image.pixel((QPointF(Caret.center()) * Image.devicePixelRatio()).toPoint())) == Korean;
            QCOMPARE(Lit, Style == InputIndicatorOptions::UnderlineCaret || Style == InputIndicatorOptions::Plain);
            Preedit(Line, {});
            QCOMPARE(Line->text(), QStringLiteral("ab"));
        }
        // Committing keeps the text and its place.
        Preedit(Line, QStringLiteral("한"));
        QInputMethodEvent Commit;
        Commit.setCommitString(QStringLiteral("한"));
        QCoreApplication::sendEvent(Line, &Commit);
        QCOMPARE(Line->text(), QStringLiteral("ab한"));
        QCOMPARE(Line->cursorPosition(), 3);

        // Other languages and formatting-only events pass unchanged.
        Preedit(Line, QStringLiteral("か"));
        QCOMPARE(Formats(Line).size(), 1);
        QCOMPARE(Formats(Line).first().format.underlineStyle(), QTextCharFormat::DashUnderline);
        Preedit(Line, {});
        QTextCharFormat Syntax;
        Syntax.setForeground(Qt::red);
        QInputMethodEvent Format(QString(), {{QInputMethodEvent::TextFormat, -3, 2, Syntax}});
        QCoreApplication::sendEvent(Line, &Format);
        QCOMPARE(Formats(Line).size(), 1);
        QCOMPARE(Formats(Line).first().format.foreground().color(), QColor(Qt::red));
        qApp->removeEventFilter(&Seen);
    }

    void compositionInComboAndTextEdits()
    {
        InputIndicator Indicator;
        Indicator.setOptions({.composition = InputIndicatorOptions::Underline});
        Indicator.setLanguageReader([](const QWidget*) { return InputLanguage::Hangul; });
        Form Window;
        auto* Combo = Window.Add(new QComboBox);
        Combo->setEditable(true);
        Combo->setEditText("ab");
        auto* Plain = Window.Add(new QPlainTextEdit("ab"));
        auto* Rich = Window.Add(new QTextEdit("ab"));
        Window.Start(Combo);
        Preedit(Combo, QStringLiteral("한"));
        QCOMPARE(Formats(Combo->lineEdit()).size(), 1);
        QCOMPARE(Formats(Combo->lineEdit()).first().format.underlineStyle(), QTextCharFormat::SingleUnderline);
        Preedit(Combo, {});
        QCOMPARE(Combo->currentText(), QStringLiteral("ab"));
        const auto Check = [&](auto* Field) {
            Field->moveCursor(QTextCursor::End);
            Field->setFocus();
            QTRY_COMPARE(Indicator.input(), Field);
            Preedit(Field, QStringLiteral("한"));
            const auto Ranges = Field->document()->firstBlock().layout()->formats();
            QCOMPARE(Ranges.size(), 1);
            QCOMPARE(Ranges.first().format.underlineColor(), Ink(InputLanguage::Hangul));
            Preedit(Field, {});
            QCOMPARE(Field->toPlainText(), QStringLiteral("ab"));
        };
        Check(Plain);
        Check(Rich);
    }

    void badgePlacement()
    {
        constexpr int Size = InputIndicator::kBadgeSize;
        InputIndicator Indicator;
        Indicator.setLanguageReader([](const QWidget*) { return InputLanguage::Hangul; });
        Form Window;
        auto* Title = Window.Add(new QWidget);
        Title->setFixedHeight(40);
        auto* Line = Window.Add(new QLineEdit("ab"));
        Window.column_->addStretch();
        Window.column_->setContentsMargins(12, 0, 12, 0);
        Window.column_->setSpacing(2);
        Window.Start(Line);
        QTRY_VERIFY(Indicator.badge() && Indicator.badge()->isVisible());
        const auto Caret = [&](const QLineEdit* Field) {
            const auto Rect = Field->inputMethodQuery(Qt::ImCursorRectangle).toRect().adjusted(5, 0, -4, -1);
            return QRect(Field->mapToGlobal(Rect.topLeft()), Rect.size());
        };
        const auto Above = [&](const QLineEdit* Field) { return Caret(Field).topLeft() - QPoint(0, Size); };
        QCOMPARE(Indicator.badge()->size(), QSize(Size, Size));
        QTRY_COMPARE(Indicator.badge()->pos(), Above(Line));
        QVERIFY(!Indicator.badge()->isActiveWindow());
        QCOMPARE(QApplication::focusWidget(), Line);

        // It follows the caret and the window.
        Line->setText("abcdefgh");
        QTRY_COMPARE(Indicator.badge()->pos(), Above(Line));
        Window.move(Window.pos() + QPoint(30, 20));
        QTRY_COMPARE(Indicator.badge()->pos(), Above(Line));

        // A title bar drawn in the window stays uncovered.
        Title->setProperty(InputIndicator::kTitleBarProperty, true);
        QTRY_COMPARE(Indicator.badge()->pos(), Caret(Line).topLeft() + QPoint(0, Caret(Line).height()));
        Title->setProperty(InputIndicator::kTitleBarProperty, false);
        QTRY_COMPARE(Indicator.badge()->pos(), Above(Line));

        // At the right edge it moves inward, at the top edge below the caret.
        QLineEdit Edge("ab", &Window);
        Edge.setAlignment(Qt::AlignRight);
        Edge.setGeometry(Window.width() - 100, 0, 100, Line->height());
        Edge.show();
        Edge.setFocus();
        QTRY_COMPARE(Indicator.input(), &Edge);
        QTRY_COMPARE(Indicator.badge()->pos(), QPoint(Window.mapToGlobal(QPoint(Window.width() - Size, 0)).x(), Caret(&Edge).top() + Caret(&Edge).height()));

        // The block shape keeps the badge over the composed letter.
        Line->setFocus();
        QTRY_COMPARE(Indicator.input(), Line);
        const auto Start = Caret(Line).left();
        Indicator.setOptions({.composition = InputIndicatorOptions::Block});
        Preedit(Line, QStringLiteral("한"));
        QTRY_VERIFY(qAbs(Indicator.badge()->pos().x() - Start) <= 1);
        Preedit(Line, {});

        // Another window takes the keyboard.
        QWidget Other;
        Other.show();
        Other.activateWindow();
        QTRY_VERIFY(Other.isActiveWindow());
        QTRY_VERIFY(!Indicator.badge()->isVisible());
    }
};

QTEST_MAIN(InputIndicatorTests)
#include "tst_inputindicator.moc"

#include <fmstyle/ThemeManager.h>
#include <fmwidgets/MarkBar.h>

#include <QAbstractButton>
#include <QApplication>
#include <QImage>
#include <QMenu>
#include <QPushButton>
#include <QSignalSpy>
#include <QTest>

using fm::ui::MarkBar;

class MarkBarTests final : public QObject
{
    Q_OBJECT

    static QList<MarkBar::Item> Items(int Count)
    {
        static const QColor Colors[]{QColor("#E8B100"), QColor("#2FA84F"), QColor("#1E96E8"), QColor("#E5484D"), QColor("#9A5BE0")};
        QList<MarkBar::Item> Result;
        for (int I = 0; I < Count; ++I)
            Result.append({QStringLiteral("word%1").arg(I + 1), 10 + I, I % 5 + 1, Colors[I % 5]});
        return Result;
    }
    static QAbstractButton* Chip(const MarkBar& Bar, int Number)
    {
        return Bar.findChild<QAbstractButton*>(QStringLiteral("markChip%1").arg(Number));
    }
    static QPoint Close(const QWidget* Chip) { return {Chip->width() - 12, Chip->height() / 2}; }

private slots:
    void initTestCase() { fm::style::ThemeManager::instance().install(*qApp); }

    void chipsActivateAndRemove()
    {
        MarkBar Bar;
        Bar.setItems(Items(3));
        Bar.resize(800, Bar.height());
        Bar.show();
        QVERIFY(QTest::qWaitForWindowExposed(&Bar));
        QCOMPARE(Bar.height(), MarkBar::kHeight);
        QCOMPARE(Bar.hiddenCount(), 0);
        QSignalSpy Activated(&Bar, &MarkBar::activated), Removed(&Bar, &MarkBar::removeRequested), Cleared(&Bar, &MarkBar::clearRequested);
        QTest::mouseClick(Chip(Bar, 2), Qt::LeftButton, {}, QPoint(40, 12));
        QCOMPARE(Activated.count(), 1);
        QCOMPARE(Activated.last().first().toInt(), 1);
        QCOMPARE(Removed.count(), 0);
        QTest::mouseClick(Chip(Bar, 3), Qt::LeftButton, {}, Close(Chip(Bar, 3)));
        QCOMPARE(Activated.count(), 1);
        QCOMPARE(Removed.count(), 1);
        QCOMPARE(Removed.last().first().toInt(), 2);
        // Pressing × and releasing elsewhere does nothing.
        QTest::mousePress(Chip(Bar, 1), Qt::LeftButton, {}, Close(Chip(Bar, 1)));
        QTest::mouseRelease(Chip(Bar, 1), Qt::LeftButton, {}, QPoint(20, 12));
        QCOMPARE(Activated.count(), 1);
        QCOMPARE(Removed.count(), 1);
        QTest::mouseClick(Bar.findChild<QPushButton*>("markClearAll"), Qt::LeftButton);
        QCOMPARE(Cleared.count(), 1);
    }

    void removalFromItsOwnSignalIsSafe()
    {
        MarkBar Bar;
        Bar.setItems(Items(3));
        Bar.resize(800, Bar.height());
        Bar.show();
        QVERIFY(QTest::qWaitForWindowExposed(&Bar));
        QObject::connect(&Bar, &MarkBar::removeRequested, &Bar, [&Bar](int Index) {
            auto Next = Bar.items();
            Next.removeAt(Index);
            Bar.setItems(Next);
        });
        for (int Left = 3; Left > 0; --Left) {
            QCOMPARE(Bar.items().size(), Left);
            QTest::mouseClick(Chip(Bar, 1), Qt::LeftButton, {}, Close(Chip(Bar, 1)));
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        }
        QVERIFY(Bar.items().isEmpty());
        QVERIFY(!Chip(Bar, 1));
    }

    void keyboard()
    {
        MarkBar Bar;
        Bar.setItems(Items(3));
        Bar.resize(800, Bar.height());
        Bar.show();
        Bar.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&Bar));
        QSignalSpy Activated(&Bar, &MarkBar::activated), Removed(&Bar, &MarkBar::removeRequested);
        Chip(Bar, 1)->setFocus(Qt::TabFocusReason);
        QTest::keyClick(Chip(Bar, 1), Qt::Key_Tab);
        QCOMPARE(QApplication::focusWidget(), Chip(Bar, 2));
        QTest::keyClick(Chip(Bar, 2), Qt::Key_Return);
        QTest::keyClick(Chip(Bar, 2), Qt::Key_Space);
        QCOMPARE(Activated.count(), 2);
        QCOMPARE(Activated.last().first().toInt(), 1);
        QTest::keyClick(Chip(Bar, 2), Qt::Key_Delete);
        QCOMPARE(Removed.count(), 1);
        QCOMPARE(Removed.last().first().toInt(), 1);
        QTest::keyClick(Chip(Bar, 2), Qt::Key_Tab);
        QCOMPARE(QApplication::focusWidget(), Chip(Bar, 3));
        QTest::keyClick(Chip(Bar, 3), Qt::Key_Tab);
        QCOMPARE(QApplication::focusWidget(), Bar.findChild<QPushButton*>("markClearAll"));
        // The focused last chip goes away: the focus stays in the bar.
        Chip(Bar, 3)->setFocus(Qt::TabFocusReason);
        Bar.setItems(Items(2));
        QCOMPARE(QApplication::focusWidget(), Chip(Bar, 2));
    }

    void overflowCollectsChips()
    {
        MarkBar Bar;
        Bar.setItems(Items(12));
        Bar.resize(Bar.sizeHint().width(), Bar.height());
        Bar.show();
        QVERIFY(QTest::qWaitForWindowExposed(&Bar));
        QCOMPARE(Bar.hiddenCount(), 0);
        auto* More = Bar.findChild<QPushButton*>("markMore");
        auto* Clear = Bar.findChild<QPushButton*>("markClearAll");
        QVERIFY(!More->isVisible());
        for (int Width = Bar.sizeHint().width() - 1; Width > 65; Width -= 7) {
            Bar.resize(Width, Bar.height());
            const int Shown = 12 - Bar.hiddenCount();
            QVERIFY(Bar.hiddenCount() > 0);
            QVERIFY(More->isVisible());
            QCOMPARE(More->text(), QStringLiteral("+%1").arg(Bar.hiddenCount()));
            QVERIFY(Clear->isVisible() || Width < 200);
            QVERIFY2(More->geometry().right() < (Clear->isVisible() ? Clear->geometry().left() : Width),
                     qPrintable(QStringLiteral("width %1, +N %2..%3, clear %4").arg(Width).arg(More->x()).arg(More->geometry().right()).arg(Clear->x())));
            QVERIFY(More->geometry().left() >= 0);
            for (int I = 1; I <= 12; ++I) {
                QCOMPARE(Chip(Bar, I)->isVisible(), I <= Shown);
                if (I <= Shown) QVERIFY(Chip(Bar, I)->geometry().right() < More->geometry().left());
            }
        }
        Bar.resize(420, Bar.height());
        const int Hidden = Bar.hiddenCount();
        auto* Menu = Bar.findChild<QMenu*>("markMoreMenu");
        emit Menu->aboutToShow();
        QCOMPARE(Menu->actions().size(), Hidden);
        QVERIFY(!Menu->actions().first()->icon().isNull());
        QSignalSpy Activated(&Bar, &MarkBar::activated);
        Menu->actions().last()->trigger();
        QCOMPARE(Activated.count(), 1);
        QCOMPARE(Activated.last().first().toInt(), 11);
        QVERIFY(Bar.minimumSizeHint().width() < 100);
    }

    void swatchFollowsTheme()
    {
        const auto& Manager = fm::style::ThemeManager::instance();
        const auto& Light = Manager.colors(fm::style::Design::PaperFluent, fm::style::Variant::Light);
        const auto& Dark = Manager.colors(fm::style::Design::PaperFluent, fm::style::Variant::Dark);
        const QColor Ink("#1E96E8");
        const auto At = [&](const auto& Colors) { return MarkBar::swatch(Ink, 0, Colors, 2).toImage().pixelColor(16, 16); };
        QCOMPARE(MarkBar::swatch(Ink, 3, Light, 1.5).size(), QSize(24, 24));
        QVERIFY(At(Light).lightness() > At(Dark).lightness());
        QCOMPARE(At(Light).alpha(), 255);
    }
};

QTEST_MAIN(MarkBarTests)
#include "tst_markbar.moc"

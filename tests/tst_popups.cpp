// 떠 있는 위젯 · 진행 고리 테스트(두 디자인) — ProgressRing(범위 · 글 · 바쁨), ToolTip(붙이기 · 숨기기 · 배치 · 꼬리 ·
// 전역 설치 · 항목 보기 설명), Menu · MenuBar(그림자 판 · 자리 · 글리프 · 항목 높이 · 메뉴 전용 아이콘 · 막대 아이콘 + 글),
// ContentDialog(단추 · 기본 단추 · 결과 · Esc · 덮는 층 · 시안2 제목 표시줄 닫기).

#include <fmstyle/MenuIcons.h>
#include <fmstyle/StyleProps.h>
#include <fmstyle/ThemeColors.h>
#include <fmstyle/ThemeManager.h>
#include <fmwidgets/Banner.h>
#include <fmwidgets/Button.h>
#include <fmwidgets/CalloutFrame.h>
#include <fmwidgets/ErrorPanel.h>
#include <fmwidgets/StarRating.h>
#include <QAccessible>
#include <fmwidgets/ContentDialog.h>
#include <fmwidgets/DialogWidgets.h>
#include <fmwidgets/Menu.h>
#include <fmwidgets/ProgressRing.h>
#include <fmwidgets/ToolTip.h>

#include <QApplication>
#include <QClipboard>
#include <QHelpEvent>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QStyleOptionMenuItem>
#include <QStyleOptionTitleBar>
#include <QTest>
#include <QTextLayout>
#include <QTimer>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;
namespace fs = fm::style;
namespace ui = fm::ui;

namespace {

void addDesigns()
{
    QTest::addColumn<int>("design");
    QTest::newRow("standard") << int(fs::Design::Standard);
    QTest::newRow("watercolor") << int(fs::Design::Watercolor);
    QTest::newRow("paperfluent") << int(fs::Design::PaperFluent);
}

void sendToolTipEvent(QWidget *target, const QPoint &pos)
{
    QHelpEvent help(QEvent::ToolTip, pos, target->mapToGlobal(pos));
    QApplication::sendEvent(target, &help);
}

} // namespace

class TestPopups : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        fs::ThemeManager::instance().setScheme(fs::ThemeManager::Scheme::Light);
        fs::ThemeManager::instance().install(*static_cast<QApplication *>(QCoreApplication::instance()));
    }
    void cleanup()
    {
        ui::ToolTip::hideText();
        fs::ThemeManager::instance().setDesign(fs::Design::Standard);
    }

    // ------------------------------------------------------------------ 진행 고리

    void progressRing()
    {
        ui::ProgressRing ring;
        QSignalSpy busy(&ring, &ui::ProgressRing::busyChanged);
        ring.setRange(0, 80);
        ring.setValue(200);
        QCOMPARE(ring.value(), 80);  // 범위 안으로
        ring.setValue(20);
        QCOMPARE(ring.text(), u"25%"_s);
        ring.setValueDisplay(ui::ProgressRing::Actual);
        QCOMPARE(ring.text(), u"20"_s);
        QVERIFY(!ring.isBusy());
        ring.setRange(0, 0);  // 진행률 모름
        QVERIFY(ring.isBusy());
        QCOMPARE(ring.text(), QString());
        QCOMPARE(busy.count(), 1);
        ring.setRange(0, 100);
        ring.setBusy(true);
        QVERIFY(ring.isBusy());
        QCOMPARE(ring.heightForWidth(64), 64);
        QCOMPARE(ring.sizeHint(), QSize(48, 48));
    }

    void starRating()
    {
        ui::StarRating rating;
        QSignalSpy edits(&rating, &ui::StarRating::valueEdited);
        rating.resize(rating.sizeHint());
        QCOMPARE(rating.value(), -1);
        rating.setMixed(true);
        auto *access = QAccessible::queryAccessibleInterface(&rating);
        QVERIFY(access);
        QCOMPARE(access->text(QAccessible::Value), u"여러 값"_s);
        const auto center = rating.rect().center();
        const auto mixed = rating.grab().toImage();
        QTest::mouseClick(&rating, Qt::LeftButton, {}, center);
        QCOMPARE(rating.value(), 3);
        QVERIFY(!rating.isMixed());
        QVERIFY(rating.grab().toImage() != mixed);
        QTest::mouseClick(&rating, Qt::LeftButton, {}, center);
        QCOMPARE(rating.value(), 0);
        for (int i = 0; i < 6; ++i) {
            QTest::keyClick(&rating, Qt::Key(Qt::Key_0 + i));
            QCOMPARE(rating.value(), i);
        }
        QTest::keyClick(&rating, Qt::Key_Left);
        QCOMPARE(rating.value(), 4);
        QTest::keyClick(&rating, Qt::Key_Delete);
        QCOMPARE(rating.value(), -1);
        QTest::keyClick(&rating, Qt::Key_Right);
        QCOMPARE(rating.value(), 1);
        QTest::keyClick(&rating, Qt::Key_Backspace);
        QCOMPARE(rating.value(), -1);
        rating.setReadOnly(true);
        QTest::keyClick(&rating, Qt::Key_4);
        QTest::mouseClick(&rating, Qt::LeftButton, {}, center);
        QCOMPARE(rating.value(), -1);
        QCOMPARE(edits.count(), 12);
    }

    void tagControls_data() { addDesigns(); }
    void tagControls()
    {
        QFETCH(int, design);
        fs::ThemeManager::instance().setDesign(fs::Design(design));
        ui::ChipButton chip(u"오디오"_s);
        const auto original = chip.sizeHint();
        QVERIFY(!chip.isFilterStyle());
        chip.setFilterStyle(true);
        chip.setCheckable(true);
        QCOMPARE(chip.sizeHint().height(), 22);
        chip.resize(chip.sizeHint());
        const auto normal = chip.grab().toImage();
        chip.click();
        QVERIFY(chip.grab().toImage() != normal);
        chip.setFilterStyle(false);
        QCOMPARE(chip.sizeHint(), original);
        for (int i = ui::glyph::Tag; i <= ui::glyph::Video; ++i)
            QVERIFY(!fs::glyphIcon(fs::Glyph(i), Qt::black, 16).pixmap(16).isNull());
        ui::CalloutFrame popup;
        QCOMPARE(popup.windowType(), Qt::Popup);
        popup.resize(200, 100);
        popup.setArrowOffset(40);
        popup.layout()->activate();
        QCOMPARE(popup.contentWidget()->x(), 10);
        const auto left = popup.grab().toImage();
        popup.setArrowSide(ui::CalloutFrame::Right);
        popup.layout()->activate();
        QCOMPARE(popup.contentWidget()->x(), 1);
        QVERIFY(popup.grab().toImage() != left);
    }

    void progressRingPaints_data() { addDesigns(); }
    void progressRingPaints()
    {
        // 72 %: 12시 바로 오른쪽(채움)은 강조색 계열, 9시(안 채움)는 아니다
        QFETCH(int, design);
        fs::ThemeManager::instance().setDesign(fs::Design(design));
        ui::ProgressRing ring;
        ring.setTextVisible(false);
        ring.resize(64, 64);
        ring.setValue(72);
        const QImage image = ring.grab().toImage();
        const auto blueish = [&](const QColor &c) { return c.alpha() > 0 && c.blue() > c.red() + 40; };
        const int ringY = design == int(fs::Design::Watercolor) ? 6 : 4;  // 시안3은 시안1 구조
        QVERIFY2(blueish(image.pixelColor(36, ringY)), qPrintable(image.pixelColor(36, ringY).name()));
        QVERIFY(!blueish(image.pixelColor(ringY, 32)));
    }

    // ------------------------------------------------------------------ 도구 설명

    void toolTipAttached_data() { addDesigns(); }
    void toolTipAttached()
    {
        QFETCH(int, design);
        fs::ThemeManager::instance().setDesign(fs::Design(design));
        QWidget window;
        auto *target = new QPushButton(u"대상"_s, &window);
        target->setGeometry(100, 100, 120, 30);
        window.resize(400, 300);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        ui::ToolTip *tip = ui::ToolTip::attach(target, u"선택한 항목을 복사합니다"_s, u"복사"_s, ui::glyph::Copy);
        tip->setPlacement(ui::ToolTip::Below);
        tip->setTailVisible(true);
        tip->setHideDelay(0);
        sendToolTipEvent(target, QPoint(10, 10));
        QTRY_VERIFY(tip->isVisible());
        QVERIFY(tip->isWindow());
        // 대상 아래 · 꼬리는 위(대상 쪽)
        const QRect panel(tip->mapToGlobal(tip->panelRect().topLeft()), tip->panelRect().size());
        const QRect anchor(target->mapToGlobal(QPoint(0, 0)), target->size());
        QVERIFY(panel.top() > anchor.bottom());
        QCOMPARE(tip->tailEdge(), Qt::TopEdge);
        QVERIFY(qAbs(panel.center().x() - anchor.center().x()) <= 2);

        QEvent leave(QEvent::Leave);
        QApplication::sendEvent(target, &leave);
        QTRY_VERIFY(!tip->isVisible());
        // 대상이 지워지면 함께 지워진다
        QPointer<ui::ToolTip> guard(tip);
        delete target;
        QVERIFY(guard.isNull());
    }

    void toolTipWrapsLongText()
    {
        ui::ToolTip tip;
        tip.setMaximumTextWidth(160);
        tip.setText(QString(u"아주 긴 설명 "_s).repeated(12));
        tip.showAt(QPoint(50, 50));
        QVERIFY(tip.isVisible());
        QVERIFY(tip.panelRect().width() <= 160 + 2 * 12 + 2);
        QVERIFY(tip.panelRect().height() > 40);  // 여러 줄
        tip.hideTip();
        QTRY_VERIFY(!tip.isVisible());
    }

    void toolTipGlobal()
    {
        auto &app = *static_cast<QApplication *>(QCoreApplication::instance());
        QWidget window;
        auto *layout = new QVBoxLayout(&window);
        auto *button = new QPushButton(u"버튼"_s);
        button->setToolTip(u"위젯 도구 설명"_s);
        auto *list = new QListWidget;
        auto *item = new QListWidgetItem(u"항목"_s, list);
        item->setToolTip(u"항목 도구 설명"_s);
        layout->addWidget(button);
        layout->addWidget(list);
        window.resize(300, 300);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        ui::ToolTip::installGlobal(app);
        QVERIFY(ui::ToolTip::isGlobalInstalled());
        sendToolTipEvent(button, QPoint(5, 5));
        QTRY_VERIFY(ui::ToolTip::shared()->isVisible());
        QCOMPARE(ui::ToolTip::shared()->text(), u"위젯 도구 설명"_s);

        const QRect itemRect = list->visualItemRect(item);
        sendToolTipEvent(list->viewport(), itemRect.center());
        QCOMPARE(ui::ToolTip::shared()->text(), u"항목 도구 설명"_s);

        QEvent leave(QEvent::Leave);
        QApplication::sendEvent(list->viewport(), &leave);
        QTRY_VERIFY(!ui::ToolTip::shared()->isVisible());
        ui::ToolTip::uninstallGlobal(app);
        QVERIFY(!ui::ToolTip::isGlobalInstalled());
    }

    // ------------------------------------------------------------------ 메뉴

    void menu_data() { addDesigns(); }
    void menu()
    {
        QFETCH(int, design);
        fs::ThemeManager::instance().setDesign(fs::Design(design));
        ui::Menu menu;
        QVERIFY(menu.property(fs::props::kOwnPanel).toBool());
        QAction *copy = menu.addAction(ui::glyph::Copy, u"복사"_s, QKeySequence(u"F5"_s));
        QVERIFY(!copy->icon().isNull());
        QCOMPARE(copy->shortcut(), QKeySequence(u"F5"_s));
        ui::Menu *sub = menu.addMenu(ui::glyph::ViewOneLine, u"정렬"_s);
        QVERIFY(sub);
        QCOMPARE(sub->title(), u"정렬"_s);
        QCOMPARE(menu.contentsMargins(), menu.shadowMargins());

        // 띄우면 판의 왼쪽 위가 QMenu가 정한 자리(그림자만큼 옮김)
        menu.popup(QPoint(200, 150));
        QTRY_VERIFY(menu.isVisible());
        const QPoint panelTopLeft = menu.mapToGlobal(menu.panelRect().topLeft());
        QVERIFY2((panelTopLeft - QPoint(200, 150)).manhattanLength() <= 1,
                 qPrintable(u"%1,%2"_s.arg(panelTopLeft.x()).arg(panelTopLeft.y())));
        // 판 바깥(그림자 자리 모서리)은 투명, 판 안은 불투명
        const QImage image = menu.grab().toImage();
        const QRect panel = menu.panelRect();
        QVERIFY(image.pixelColor(panel.center().x(), panel.top() + 2).alpha() == 255);
        QVERIFY(image.pixelColor(image.width() - 1, 0).alpha() < 255);
        menu.hide();

        menu.setItemHeight(36);
        QCOMPARE(menu.actionGeometry(copy).height(), 36);
    }

    void persistentCheck_data() { addDesigns(); }
    void persistentCheck()
    {
        QFETCH(int, design);
        auto &theme = fs::ThemeManager::instance();
        theme.setDesign(fs::Design(design));
        for (auto scheme : {fs::ThemeManager::Scheme::Dark, fs::ThemeManager::Scheme::Light}) {
            theme.setScheme(scheme);
            ui::Menu menu;
            menu.setAnimated(false);
            auto *field = menu.addPersistentCheck(u"아티스트"_s, true);
            auto *normal = menu.addAction(u"기본 열"_s);
            QSignalSpy triggered(field, &QAction::triggered);
            menu.popup({60, 60});
            menu.setActiveAction(field);
            QTRY_VERIFY(menu.isVisible());
            const auto checked = menu.grab().toImage();
            QTest::mouseClick(&menu, Qt::LeftButton, {}, menu.actionGeometry(field).center());
            QVERIFY(menu.isVisible() && !field->isChecked());
            QVERIFY(menu.grab().toImage() != checked);
            QTest::keyClick(&menu, Qt::Key_Return);
            QVERIFY(menu.isVisible() && field->isChecked());
            QTest::keyClick(&menu, Qt::Key_Space);
            QVERIFY(menu.isVisible() && !field->isChecked());
            QCOMPARE(triggered.count(), 3);
            QTest::keyClick(&menu, Qt::Key_Escape);
            QVERIFY(!menu.isVisible());
            menu.popup({60, 60});
            menu.setActiveAction(normal);
            QTest::keyClick(&menu, Qt::Key_Return);
            QVERIFY(!menu.isVisible());
        }
    }

    // 메뉴 전용 아이콘(fm.menuIcon, 시안 12차): 메뉴에서만 그 그림을 쓰고 액션 아이콘은 그대로, 모르는 키는 빈 아이콘,
    // 빈 키는 액션 아이콘을 메뉴에서 숨김, 키가 있는 항목이 있으면 아이콘 칸(maxIconWidth)이 생긴다.
    void menuIconProperty_data() { addDesigns(); }
    void menuIconProperty()
    {
        QFETCH(int, design);
        fs::ThemeManager::instance().setDesign(fs::Design(design));
        struct Probe : ui::Menu
        {
            using ui::Menu::initStyleOption;
        };
        const auto optionFor = [](const Probe &menu, QAction *action) {
            QStyleOptionMenuItem option;
            menu.initStyleOption(&option, action);
            return option;
        };
        Probe menu;
        QAction *keyed = menu.addAction(u"복사"_s);
        keyed->setProperty(fs::kMenuIconProperty, u"copy"_s);
        QAction *plain = menu.addAction(u"새로 고침"_s);
        QAction *unknown = menu.addAction(u"모름"_s);
        unknown->setProperty(fs::kMenuIconProperty, u"no-such-icon"_s);
        QAction *hidden = menu.addAction(fs::menuIcon(u"save"), u"저장"_s);
        hidden->setProperty(fs::kMenuIconProperty, QString());

        const QStyleOptionMenuItem keyedOption = optionFor(menu, keyed);
        QVERIFY(!keyedOption.icon.isNull());
        QVERIFY(keyedOption.maxIconWidth > 0);
        QVERIFY(keyed->icon().isNull());  // 액션 아이콘(도구 막대 등)은 그대로
        QVERIFY(optionFor(menu, plain).icon.isNull());
        QCOMPARE(optionFor(menu, plain).maxIconWidth, keyedOption.maxIconWidth);  // 메뉴 전체가 같은 칸
        QVERIFY(optionFor(menu, unknown).icon.isNull());
        QVERIFY(optionFor(menu, hidden).icon.isNull());
        QVERIFY(!hidden->icon().isNull());

        // 키가 있는 항목이 없으면 아이콘 칸도 없다. 나중에 붙인 키도 다음에 열 때 센다.
        Probe bare;
        QAction *only = bare.addAction(u"하나"_s);
        QCOMPARE(optionFor(bare, only).maxIconWidth, 0);
        only->setProperty(fs::kMenuIconProperty, u"gear"_s);
        emit bare.aboutToShow();
        QVERIFY(optionFor(bare, only).maxIconWidth > 0);
        QVERIFY(!optionFor(bare, only).icon.isNull());

        // 그린 메뉴에 그림이 보인다(액션 아이콘 없이)
        menu.setAnimated(false);
        menu.popup(QPoint(80, 80));
        QTRY_VERIFY(menu.isVisible());
        const QImage image = menu.grab().toImage();
        const QRect row = menu.actionGeometry(keyed);
        const QColor fg = fs::themeColorsFor(&menu)[fs::Token::Fg];
        int ink = 0;
        for (int y = row.top(); y <= row.bottom(); ++y)
            for (int x = row.left(); x < row.left() + 40; ++x) {
                const QColor c = image.pixelColor(x, y);
                ink += qAbs(c.red() - fg.red()) + qAbs(c.green() - fg.green()) + qAbs(c.blue() - fg.blue()) < 24;
            }
        QVERIFY2(ink >= 8, qPrintable(QString::number(ink)));
        menu.hide();
    }

    void menuBar_data() { addDesigns(); }
    void menuBar()
    {
        QFETCH(int, design);
        fs::ThemeManager::instance().setDesign(fs::Design(design));
        ui::MenuBar bar;
        bar.setNativeMenuBar(false);
        ui::Menu *file = bar.addMenu(u"파일"_s);
        QVERIFY(file);
        QAction *refresh = bar.addAction(ui::glyph::Refresh, u"새로 고침"_s);
        QAction *plain = bar.QMenuBar::addAction(u"새로 고침"_s);
        bar.show();
        QVERIFY(QTest::qWaitForWindowExposed(&bar));
        // 아이콘 + 글 항목은 글만 있는 같은 이름 항목보다 아이콘만큼 넓다(Qt 기본은 아이콘만)
        QVERIFY(bar.actionGeometry(refresh).width() >= bar.actionGeometry(plain).width() + 16);
    }

    // ------------------------------------------------------------------ 내용 대화상자

    void contentDialog_data() { addDesigns(); }
    void contentDialog()
    {
        QFETCH(int, design);
        fs::ThemeManager::instance().setDesign(fs::Design(design));
        QWidget window;
        window.resize(500, 400);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        ui::ContentDialog dialog(&window);
        dialog.setTitle(u"영구 삭제할까요?"_s);
        dialog.setText(u"되돌릴 수 없습니다."_s);
        dialog.setPrimaryButtonText(u"삭제"_s);
        dialog.setCloseButtonText(u"취소"_s);
        QVERIFY(dialog.button(ui::ContentDialog::PrimaryButton)->isVisibleTo(&dialog));
        QVERIFY(!dialog.button(ui::ContentDialog::SecondaryButton)->isVisibleTo(&dialog));  // 글이 비면 숨김
        QVERIFY(dialog.button(ui::ContentDialog::PrimaryButton)->isDefault());
        dialog.setDefaultButton(ui::ContentDialog::CloseButton);
        QVERIFY(dialog.button(ui::ContentDialog::CloseButton)->isDefault());
        QVERIFY(!dialog.button(ui::ContentDialog::PrimaryButton)->isDefault());

        // 기본 단추 → Primary, 그동안 부모 창을 덮는 층이 있다
        bool smokeSeen = false;
        QTimer::singleShot(0, &dialog, [&] {
            smokeSeen = window.findChild<QWidget *>(u"fmContentDialogSmoke"_s) != nullptr;
            dialog.button(ui::ContentDialog::PrimaryButton)->click();
        });
        QCOMPARE(dialog.exec(), int(ui::ContentDialog::Primary));
        QVERIFY(smokeSeen);
        QTRY_VERIFY(!window.findChild<QWidget *>(u"fmContentDialogSmoke"_s));

        // Esc = None
        QTimer::singleShot(0, &dialog, [&] { QTest::keyClick(&dialog, Qt::Key_Escape); });
        QCOMPARE(dialog.exec(), int(ui::ContentDialog::None));

        // 시안2: 제목 표시줄의 닫기 단추 = None, 시안1은 제목 표시줄이 없다
        if (design == int(fs::Design::Watercolor)) {
            QSignalSpy closed(&dialog, &ui::ContentDialog::closeButtonClicked);
            QTimer::singleShot(0, &dialog, [&] {
                // 스타일이 정한 제목 표시줄 닫기 단추 자리를 눌렀다 뗀다
                QStyleOptionTitleBar opt;
                opt.initFrom(&dialog);
                opt.rect = dialog.captionRect();
                opt.titleBarFlags = Qt::Dialog | Qt::WindowTitleHint | Qt::WindowSystemMenuHint;
                opt.subControls = QStyle::SC_TitleBarLabel | QStyle::SC_TitleBarCloseButton;
                const QPoint close = dialog.style()->subControlRect(QStyle::CC_TitleBar, &opt, QStyle::SC_TitleBarCloseButton, &dialog).center();
                QTest::mousePress(&dialog, Qt::LeftButton, Qt::NoModifier, close);
                QTest::mouseRelease(&dialog, Qt::LeftButton, Qt::NoModifier, close);
            });
            QTimer::singleShot(2000, &dialog, [&] { dialog.reject(); });  // 실패해도 멈추지 않게
            QCOMPARE(dialog.exec(), int(ui::ContentDialog::None));
            QCOMPARE(closed.count(), 1);
        } else {
            QVERIFY(dialog.captionRect().isEmpty());
        }
    }

    void contentDialogAsk()
    {
        QWidget window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTimer::singleShot(0, &window, [] {
            for (QWidget *w : QApplication::topLevelWidgets()) {
                if (auto *d = qobject_cast<ui::ContentDialog *>(w); d && d->isVisible())
                    d->button(ui::ContentDialog::SecondaryButton)->click();
            }
        });
        const auto r = ui::ContentDialog::ask(&window, u"제목"_s, u"글"_s, u"예"_s, u"아니요"_s);
        QCOMPARE(r, ui::ContentDialog::Secondary);
    }

    // ------------------------------------------------------------------ 배너 둘째 줄 · 단추 · 닫기

    void bannerDetailActionsClose()
    {
        ui::Banner plain(ui::Banner::Info, ui::glyph::Info, u"한 줄"_s);
        plain.resize(260, plain.sizeHint().height());
        plain.show();
        QVERIFY(QTest::qWaitForWindowExposed(&plain));
        const int single = plain.sizeHint().height();
        // 쓰지 않은 부품은 숨어 있어 예전 한 줄 배너와 크기가 같다.
        QVERIFY(!plain.findChild<QWidget *>(u"bannerDetail"_s)->isVisible());
        QVERIFY(!plain.findChild<QWidget *>(u"bannerActions"_s)->isVisible());
        QVERIFY(!plain.findChild<QWidget *>(u"bannerClose"_s));

        ui::Banner banner(ui::Banner::Info, ui::glyph::Info, u"<b>세션을 가져왔습니다</b>"_s);
        banner.setDetail(u"문서 3개 · 워크스페이스 밖 파일 1개"_s);
        auto *undo = banner.addAction(u"되돌리기"_s);
        banner.setClosable(true);
        banner.resize(260, banner.sizeHint().height());
        banner.show();
        QVERIFY(QTest::qWaitForWindowExposed(&banner));
        QCOMPARE(banner.detail(), u"문서 3개 · 워크스페이스 밖 파일 1개"_s);
        QVERIFY(banner.findChild<QWidget *>(u"bannerDetail"_s)->isVisible());
        QVERIFY(banner.findChild<QWidget *>(u"bannerActions"_s)->isVisible());
        QVERIFY(banner.sizeHint().height() > single);
        QSignalSpy clicked(undo, &QAbstractButton::clicked);
        undo->click();
        QCOMPARE(clicked.count(), 1);
        QSignalSpy closed(&banner, &ui::Banner::closeRequested);
        auto *close = banner.findChild<QAbstractButton *>(u"bannerClose"_s);
        QVERIFY(close && close->isVisible());
        close->click();
        QCOMPARE(closed.count(), 1);
        banner.setClosable(false);
        QVERIFY(!close->isVisible());
        banner.clearActions();
        QTRY_VERIFY(!banner.findChild<QWidget *>(u"bannerActions"_s)->isVisible());
        banner.setDetail({});
        QVERIFY(!banner.findChild<QWidget *>(u"bannerDetail"_s)->isVisible());
    }

    // ------------------------------------------------------------------ 오류 패널(Carbon 시안 errors-system)

    void errorPanelPlacements()
    {
        fs::ThemeManager::instance().setDesign(fs::Design::PaperFluent);
        const auto restore = qScopeGuard([] { fs::ThemeManager::instance().setDesign(fs::Design::Standard); });

        // ③ 빈 상태 — 목록 자리: 그림 32, 제목 · 설명 최대 폭 600, 단추 32(종이색 sm), 위 구분선만큼 여백 + 1.
        ui::ErrorPanel page(ui::ErrorPanel::Page);
        page.setIcon(ui::ErrorPanel::MissingFolder);
        page.setTitle(u"없는 폴더를 찾을 수 없습니다"_s);
        page.setDescription(u"C:\\Projects 안에 이 이름의 폴더가 없습니다."_s);
        page.setHint(u"이동 · 삭제되었거나 이름이 바뀌었을 수 있습니다."_s);
        page.setImpact(u"바뀐 파일은 없습니다."_s);
        auto *parent = page.addAction(u"parent"_s, u"상위 폴더로"_s, ui::ErrorPanel::Primary);
        auto *back = page.addAction(u"back"_s, u"이전 위치로"_s);
        auto *retry = page.addAction(u"retry"_s, u"다시 시도"_s, ui::ErrorPanel::Ghost);
        page.setDetails(u"path-not-found · win32:3"_s, u"오류 코드: win32:3\n대상: C:\\Projects\\없는 폴더"_s);
        page.resize(900, 600);
        page.show();
        QVERIFY(QTest::qWaitForWindowExposed(&page));
        auto *icon = page.findChild<QWidget *>(u"errorIcon"_s);
        QVERIFY(icon && icon->isVisible());
        QCOMPARE(icon->size(), QSize(32, 32));
        QCOMPARE(icon->pos(), QPoint(32, 24 + 1));
        auto *title = page.findChild<QLabel *>(u"errorTitle"_s);
        QVERIFY(title->isVisible());
        QCOMPARE(title->text(), page.title());
        QVERIFY(title->width() <= 600);
        // 설명은 원인 + 보충 한 단락(.sec), 보충 줄은 따로 보이지 않는다.
        auto *description = page.findChild<QLabel *>(u"errorDescription"_s);
        QVERIFY(description->text().contains(u"이동 · 삭제"_s));
        QVERIFY(!page.findChild<QLabel *>(u"errorHint"_s)->isVisible());
        QVERIFY(page.findChild<QWidget *>(u"errorImpactRow"_s)->isVisible());
        QCOMPARE(parent->height(), 32);
        QCOMPARE(parent->role(), ui::Button::Primary);
        QCOMPARE(retry->role(), ui::Button::Subtle);
        QCOMPARE(parent->objectName(), u"errorAction.parent"_s);
        // 줄 사이 16 — 그림 · 글 · 영향 · 단추 · 세부 정보.
        QCOMPARE(title->mapTo(&page, QPoint()).y(), icon->geometry().bottom() + 1 + 16);
        QVERIFY(parent->mapTo(&page, QPoint()).y() >= page.findChild<QWidget *>(u"errorImpactRow"_s)->geometry().bottom() + 16);
        auto *toggle = page.findChild<QAbstractButton *>(u"errorDetailsToggle"_s);
        QVERIFY(toggle->isVisible());
        QCOMPARE(toggle->mapTo(&page, QPoint()).y(), parent->mapTo(&page, QPoint()).y() + parent->height() + 16);
        auto *summary = page.findChild<QLabel *>(u"errorSummary"_s);
        QCOMPARE(summary->text(), u"path-not-found · win32:3"_s);
        // 왼쪽 맞춤 줄에서도 코드 요약이 다 보인다(줄여 그리지 않음).
        QVERIFY(summary->isVisible());
        QVERIFY(summary->width() >= summary->fontMetrics().horizontalAdvance(summary->text()));
        // 세부 정보는 접혀 있고 복사 단추도 펼쳤을 때만.
        QVERIFY(!page.findChild<QWidget *>(u"errorDetails"_s)->isVisible());
        QVERIFY(!page.findChild<QWidget *>(u"errorCopy"_s)->isVisible());
        // Tab 순서 = 보이는 순서(행동 단추 → 세부 정보).
        QCOMPARE(parent->nextInFocusChain(), back);
        QCOMPARE(back->nextInFocusChain(), retry);
        QCOMPARE(retry->nextInFocusChain(), toggle);
        // 상황마다 순서를 바꾸면 Tab 순서도 따라간다(다시 시도를 맨 앞으로).
        page.setActionOrder({u"retry"_s, u"parent"_s});
        QCOMPARE(page.actions().first(), retry);
        QCOMPARE(retry->nextInFocusChain(), parent);
        QCOMPARE(back->nextInFocusChain(), toggle);
        QTRY_VERIFY(retry->x() < parent->x());
        QVERIFY(page.focusPrimaryAction());
        QTRY_COMPARE(QApplication::focusWidget(), parent);
        QSignalSpy triggered(&page, &ui::ErrorPanel::actionTriggered);
        QTest::keyClick(parent, Qt::Key_Return);
        QTest::keyClick(parent, Qt::Key_Tab);
        QTRY_COMPARE(QApplication::focusWidget(), back);
        retry->click();
        QCOMPARE(triggered.count(), 2);
        QCOMPARE(triggered.at(0).at(0).toString(), u"parent"_s);
        QCOMPARE(triggered.at(1).at(0).toString(), u"retry"_s);

        // ① 알림 띠 — 왼쪽 선 3 + 16, 위 8 + 구분선 1, 그림 20(위 4), 작은 단추 24, 닫기.
        ui::ErrorPanel band(ui::ErrorPanel::Inline);
        band.setTitle(u"깨진 묶음.zip을 열 수 없습니다"_s);
        band.setDescription(u"압축 파일 구조가 손상되어 안의 목록을 읽지 못했습니다."_s);
        auto *small = band.addAction(u"retry"_s, u"다시 시도"_s, ui::ErrorPanel::Ghost);
        band.setDetails(u"archive-unreadable"_s, u"오류 코드: archive-unreadable"_s);
        band.setClosable(true);
        band.resize(700, band.sizeHint().height());
        band.show();
        QVERIFY(QTest::qWaitForWindowExposed(&band));
        auto *bandIcon = band.findChild<QWidget *>(u"errorIcon"_s);
        QCOMPARE(bandIcon->pos(), QPoint(3 + 16, 8 + 1));
        QCOMPARE(bandIcon->size(), QSize(20, 24));
        QCOMPARE(small->height(), 24);
        QCOMPARE(band.findChild<QLabel *>(u"errorTitle"_s)->mapTo(&band, QPoint()).x(), 3 + 16 + 20 + 16);
        auto *close = band.findChild<QAbstractButton *>(u"errorClose"_s);
        QVERIFY(close && close->isVisible());
        QSignalSpy closed(&band, &ui::ErrorPanel::closeRequested);
        close->click();
        QCOMPARE(closed.count(), 1);
        // 넓은 배치(비교 창): 단추 · 세부 정보 줄이 글 오른쪽, 글 아래로 내려가지 않는다.
        band.setActionsAtEnd(true);
        band.setEdgeLines(Qt::BottomEdge);
        band.resize(1200, band.sizeHint().height());
        QTRY_VERIFY(small->mapTo(&band, QPoint()).x() > band.findChild<QLabel *>(u"errorTitle"_s)->mapTo(&band, QPoint()).x() + 100);
        QCOMPARE(bandIcon->pos(), QPoint(3 + 16, 8));

        // ④ 대화상자 본문 — 제목 · 그림 · 단추 줄은 대화상자가 맡고, 세부 정보는 테두리 상자(머리 줄 32 + 복사).
        ui::ErrorPanel dialog(ui::ErrorPanel::Dialog);
        dialog.setTitle(u"main.cpp를 복사하지 못했습니다"_s);
        dialog.setDescription(u"대상 드라이브 Q:를 찾을 수 없습니다."_s);
        dialog.setHint(u"드라이브가 분리되었거나 경로를 잘못 입력했을 수 있습니다."_s);
        dialog.addField(u"원본"_s, u"C:\\Projects\\main.cpp"_s);
        dialog.addField(u"대상"_s, u"Q:\\없는 드라이브\\대상"_s);
        dialog.addAction(u"retry"_s, u"다시 시도"_s);
        dialog.setDetails(u"target-missing · win32:3"_s, u"오류 코드: win32:3"_s);
        dialog.resize(608, dialog.sizeHint().height());
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        QVERIFY(!dialog.findChild<QLabel *>(u"errorTitle"_s)->isVisible());
        QVERIFY(!dialog.findChild<QWidget *>(u"errorIcon"_s)->isVisible());
        QVERIFY(!dialog.findChild<QWidget *>(u"errorActions"_s)->isVisible());
        QVERIFY(dialog.findChild<QLabel *>(u"errorHint"_s)->isVisible());
        QVERIFY(dialog.findChild<QWidget *>(u"errorFields"_s)->isVisible());
        auto *box = dialog.findChild<QWidget *>(u"errorDetails"_s);
        QVERIFY(box->isVisible());
        QCOMPARE(box->width(), dialog.width());
        QCOMPARE(box->height(), 32);
        QVERIFY(dialog.findChild<QWidget *>(u"errorCopy"_s)->isVisible());
        QVERIFY(box->isAncestorOf(dialog.findChild<QWidget *>(u"errorDetailsToggle"_s)));
    }

    void errorPanelDetailsFoldAndCopy()
    {
        ui::ErrorPanel page(ui::ErrorPanel::Page);
        page.setTitle(u"손상된 보고서.pdf를 열지 못했습니다"_s);
        page.addAction(u"reload"_s, u"다시 열기"_s, ui::ErrorPanel::Primary);
        page.setDetails(u"document-decode-invalid-xref · pdf"_s, u"오류 코드: document-decode-invalid-xref\n대상: C:\\문서\\손상된 보고서.pdf"_s);
        page.resize(800, 500);
        page.show();
        QVERIFY(QTest::qWaitForWindowExposed(&page));
        auto *toggle = page.findChild<QAbstractButton *>(u"errorDetailsToggle"_s);
        auto *details = page.findChild<QWidget *>(u"errorDetails"_s);
        auto *copy = page.findChild<QAbstractButton *>(u"errorCopy"_s);
        QVERIFY(!details->isVisible());
        QCOMPARE(toggle->text(), u"세부 정보 ▸"_s);
        QCOMPARE(toggle->accessibleName(), u"세부 정보"_s);
        QSignalSpy toggled(&page, &ui::ErrorPanel::detailsToggled);
        // 키보드: 포커스를 받고 Space 로 펼친다.
        toggle->setFocus(Qt::TabFocusReason);
        QTRY_COMPARE(QApplication::focusWidget(), toggle);
        QTest::keyClick(toggle, Qt::Key_Space);
        QTRY_VERIFY(details->isVisible());
        QVERIFY(page.isDetailsExpanded());
        QCOMPARE(toggled.count(), 1);
        QCOMPARE(toggled.at(0).at(0).toBool(), true);
        QCOMPARE(toggle->text(), u"세부 정보 ▾"_s);
        QVERIFY(copy->isVisible());
        auto *body = page.findChild<QLabel *>(u"errorDetailText"_s);
        QVERIFY(body->text().contains(u"document-decode-invalid-xref"_s));
        QVERIFY(body->textInteractionFlags().testFlag(Qt::TextSelectableByKeyboard));
        // 복사: 요약 줄이 본문에 없으면 맨 위에 더해 한 번에.
        QSignalSpy copied(&page, &ui::ErrorPanel::detailsCopied);
        copy->click();
        QCOMPARE(copied.count(), 1);
        const QString clip = QGuiApplication::clipboard()->text();
        QVERIFY(clip.startsWith(u"document-decode-invalid-xref · pdf\n"_s));
        QVERIFY(clip.contains(u"손상된 보고서.pdf"_s));
        QCOMPARE(copied.at(0).at(0).toString(), clip);
        // 다시 접기.
        QTest::keyClick(toggle, Qt::Key_Space);
        QTRY_VERIFY(!details->isVisible());
        QVERIFY(!copy->isVisible());
        QCOMPARE(toggled.count(), 2);
        // 긴 경로: 보이는 설명 · 제목만 구분자 뒤에 줄 바꿈 자리(U+200B), 원문 · 접근성 · 세부 정보 · 복사는 그대로.
        const QString longPath = u"C:\\Users\\someone\\AppData\\Local\\Temp\\claude\\scratchpad\\fixture"_s;
        page.setTitle(u"%1\\없는 폴더를 찾을 수 없습니다"_s.arg(longPath));
        page.setDescription(u"%1 안에 이 이름의 폴더가 없습니다."_s.arg(longPath));
        auto *shown = page.findChild<QLabel *>(u"errorDescription"_s);
        QVERIFY(shown->text().contains(u"\\\u200BUsers\\\u200B"_s));
        QCOMPARE(shown->text().count(QChar(0x200B)), longPath.count(u'\\'));
        QVERIFY(page.findChild<QLabel *>(u"errorTitle"_s)->text().contains(QChar(0x200B)));
        QVERIFY(!page.description().contains(QChar(0x200B)));
        QVERIFY(!page.title().contains(QChar(0x200B)));
        QVERIFY(!page.accessibleName().contains(QChar(0x200B)));
        QVERIFY(!page.accessibleDescription().contains(QChar(0x200B)));
        QVERIFY(!body->text().contains(QChar(0x200B)));
        page.copyDetails();
        QVERIFY(!QGuiApplication::clipboard()->text().contains(QChar(0x200B)));
        // 좁은 폭에서도 앞 조각(C:)만 남기고 통째로 내려가지 않는다 — 첫 줄이 경로 안쪽까지 이어진다.
        page.resize(420, 500);
        QTRY_VERIFY(shown->width() <= 420);
        QVERIFY(shown->height() > shown->fontMetrics().height());
        {
            QTextLayout layout(shown->text(), shown->font());
            QTextOption option;
            option.setWrapMode(QTextOption::WordWrap);
            layout.setTextOption(option);
            layout.beginLayout();
            QTextLine first = layout.createLine();
            first.setLineWidth(shown->contentsRect().width());
            const int firstLength = first.textLength();
            layout.endLayout();
            QVERIFY2(firstLength > 10, qPrintable(QString::number(firstLength)));
        }
        // 세부 정보가 없으면 줄을 숨기고, 단추를 지우면 단추 줄도 숨긴다.
        page.setDetails({}, {});
        QTRY_VERIFY(!page.findChild<QWidget *>(u"errorDetailRow"_s)->isVisible());
        page.clearActions();
        QTRY_VERIFY(!page.findChild<QWidget *>(u"errorActions"_s)->isVisible());
        QVERIFY(!page.focusPrimaryAction());
    }

    // ------------------------------------------------------------------ 두 줄 선택 카드

    void choiceCardTwoLines()
    {
        QWidget host;
        auto *layout = new QVBoxLayout(&host);
        auto *one = new ui::ChoiceCard(u"한 줄"_s, &host);
        auto *two = new ui::ChoiceCard(u"docs"_s, &host);
        two->setDescription(u"D:\\Docs"_s);
        two->setTag(u"최근 · 문서 5개"_s);
        two->setFileKind(ui::ChoiceCard::NoKind);
        auto *folder = new ui::ChoiceCard(u"guide"_s, &host);
        folder->setFileKind(ui::ChoiceCard::FolderKind);
        folder->setDescription(u"D:\\Docs\\guide"_s);
        layout->addWidget(one);
        layout->addWidget(two);
        layout->addWidget(folder);
        host.resize(240, 200);
        host.show();
        QVERIFY(QTest::qWaitForWindowExposed(&host));
        QCOMPARE(one->sizeHint().height(), 40);
        QCOMPARE(two->sizeHint().height(), 48);
        QCOMPARE(two->tag(), u"최근 · 문서 5개"_s);
        two->setChecked(true);
        // 그리기가 두 줄 · 칩 · 아이콘 없음 · 폴더 아이콘에서 문제없이 끝난다(체크 · 해제 둘 다).
        QVERIFY(!two->grab().isNull());
        QVERIFY(!folder->grab().isNull());
        two->setDescription({});
        QCOMPARE(two->sizeHint().height(), 40);
    }
};

QTEST_MAIN(TestPopups)
#include "tst_popups.moc"

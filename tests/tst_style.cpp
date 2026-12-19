// Qt 표준 위젯 스타일 테스트(두 디자인) — 목업에 없는 Qt 기능: 틀 없는 콤보 · 스핀, 읽기 전용 입력, 납작한 단추,
// 도구 단추 메뉴(분할 칸 폭 · 드롭다운 꺾쇠 자리 · 누름 단추 폭은 그대로), 그룹 상자 제목 정렬 · 납작, 콤보 펼친 목록.

#include <fmstyle/FmStyle.h>
#include <fmwidgets/SettingsWidgets.h>
#include <QListWidget>
#include <fmwidgets/HexBufferEditor.h>
#include <fmwidgets/DialogWidgets.h>
#include <fmwidgets/ValueInputs.h>
#include <fmstyle/StylePaint.h>
#include <fmstyle/Glyphs.h>
#include <fmstyle/MenuIcons.h>
#include <fmstyle/PaperFluentStyle.h>
#include <fmstyle/StyleProps.h>
#include <fmstyle/ThemeManager.h>
#include <fmwidgets/Button.h>
#include <fmwidgets/FindBox.h>
#include <fmwidgets/PanelTabStrip.h>
#include <fmwidgets/CommandLine.h>
#include <fmwidgets/FunctionKeyBar.h>
#include <fmwidgets/WindowChrome.h>
#include <fmwidgets/CardForm.h>
#include <fmwidgets/Card.h>
#include <fmwidgets/DialogHeader.h>
#include <fmwidgets/WrapCheckBox.h>
#include <fmwidgets/BreadcrumbBar.h>
#include <fmwidgets/DriveButton.h>
#include <fmwidgets/Menu.h>
#include <fmwidgets/PanelStatusBar.h>
#include <QSignalSpy>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QPushButton>
#include <QScopeGuard>
#include <QSet>
#include <QSpinBox>
#include <QStyleFactory>
#include <QStyleOption>
#include <QTabBar>
#include <QTableWidget>
#include <QTest>
#include <QToolBar>
#include <QToolButton>
#include <fmwidgets/SegmentedControl.h>
#include <QVBoxLayout>

#include <cmath>
#include <memory>

using namespace Qt::StringLiterals;
namespace fs = fm::style;

namespace {

/// 위젯 하나를 담아 보이는 창 — 스타일 polish · 배치가 끝난 뒤 그림을 얻는다.
struct Host
{
    QWidget window;
    QVBoxLayout *layout = new QVBoxLayout(&window);

    template <typename W>
    W *add(W *widget)
    {
        layout->addWidget(widget);
        return widget;
    }
    void show()
    {
        window.resize(320, 240);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
    }
};

QImage shot(QWidget *w)
{
    QImage image = w->grab().toImage();
    image.setDevicePixelRatio(1.0);
    return image;
}

int colorDistance(const QColor &a, const QColor &b)
{
    return qAbs(a.red() - b.red()) + qAbs(a.green() - b.green()) + qAbs(a.blue() - b.blue());
}

QColor blend(const QColor &a, const QColor &b, qreal t)
{
    return QColor::fromRgbF(float(a.redF() + (b.redF() - a.redF()) * t), float(a.greenF() + (b.greenF() - a.greenF()) * t),
                            float(a.blueF() + (b.blueF() - a.blueF()) * t));
}

/// 아이콘에서 가장 진한(불투명한) 점의 색.
QColor inkOf(const QIcon &icon, QIcon::Mode mode, QIcon::State state)
{
    const QImage image = icon.pixmap(QSize(16, 16), 1.0, mode, state).toImage().convertToFormat(QImage::Format_ARGB32);
    QColor ink;
    int alpha = 0;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x)
            if (const QColor c = image.pixelColor(x, y); c.alpha() > alpha) {
                alpha = c.alpha();
                ink = c;
            }
    ink.setAlpha(255);
    return ink;
}

} // namespace

/// 세 디자인 행 — 테스트마다 같은 데이터.
void addDesigns()
{
    QTest::addColumn<int>("design");
    QTest::newRow("standard") << int(fs::Design::Standard);
    QTest::newRow("watercolor") << int(fs::Design::Watercolor);
    QTest::newRow("paperfluent") << int(fs::Design::PaperFluent);
}

class TestStyle : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        fs::ThemeManager::instance().setScheme(fs::ThemeManager::Scheme::Light);
        fs::ThemeManager::instance().install(*static_cast<QApplication *>(QCoreApplication::instance()));
    }
    void cleanup() { fs::ThemeManager::instance().setDesign(fs::Design::Standard); }

    void settingsNavigation()
    {
        Host host;
        auto *list = host.add(new QListWidget);
        using D = fm::ui::SettingsDelegate;
        list->setItemDelegate(new D(D::Navigation, list));
        auto *group = new QListWidgetItem(u"설정"_s, list);
        group->setData(D::Heading, true);
        auto *row = new QListWidgetItem(u"항목"_s, list);
        row->setData(D::Count, 3);
        host.show();
        QVERIFY(list->sizeHintForRow(1) >= 32);
        list->setItemDelegate(new D(D::Results, list));
        row->setData(D::Reason, u"설명"_s);
        QVERIFY(list->sizeHintForRow(1) >= 48);
        QVERIFY(!shot(list).isNull());
        fm::ui::highlightSetting(list);
        QPointer<QWidget> frame = list->findChild<QWidget *>(u"fm.settings.highlight"_s);
        QVERIFY(frame && frame->testAttribute(Qt::WA_TransparentForMouseEvents));
        host.window.resize(400, 300);
        QTRY_COMPARE(frame->geometry(), list->rect());
        QTRY_VERIFY(frame.isNull());
        fm::ui::highlightSetting(list);
        list->hide();
        QTRY_VERIFY(!list->findChild<QWidget *>(u"fm.settings.highlight"_s));
    }

    void roleFonts()
    {
        auto& Manager = fs::ThemeManager::instance();
        Manager.setDesign(fs::Design::PaperFluent);
        const auto Restore = qScopeGuard([&] { Manager.setUiFontPx(15); });
        QSignalSpy Changed(&Manager, &fs::ThemeManager::fontsChanged);
        QCOMPARE(Manager.uiScale(), 1.0);
        const auto Base = QFont(u"Malgun Gothic"_s);
        QCOMPARE(fs::pixelFont(Base, 12).pointSizeF(), 9.0);
        for (const auto Px : {10.0, 11.0, 11.5}) {
            QCOMPARE(fs::badgeFont(Px).pointSizeF(), Px * 0.75);
            QCOMPARE(fs::badgeFont(Px).families().first(), Manager.monoFontFamily());
        }
        const auto Tag = fs::pixelFont(Base, 11.5, QFont::DemiBold);
        QCOMPARE(Tag.family(), Base.family());
        QCOMPARE(Tag.pointSizeF(), 11.5 * 0.75);
        const auto Text = u"선택지 · 글꼴"_s;
        QCOMPARE(fs::tagSize(Text, fs::Tone::Info, false, false).width(),
                 qCeil(QFontMetricsF(fs::pixelFont(QFont(), 11.5, QFont::DemiBold)).horizontalAdvance(Text)) + 16);
        fm::ui::PanelTabStrip Tabs;
        fm::ui::CommandLine Command;
        fm::ui::FunctionKeyBar Keys;
        auto *Button = Keys.addKey(u"F1"_s, u"도움말"_s);
        // 종이색 메인 창 띠(Carbon 시안 SPEC 8): 패널 탭 32 · 명령 줄 40 · 기능 키 막대 48(단추 32)
        QCOMPARE(Tabs.height(), 32);
        QCOMPARE(Command.height(), 40);
        QCOMPARE(Keys.height(), 48);
        QCOMPARE(Button->height(), 32);
        Manager.setUiFontPx(18);
        Manager.setUiFontPx(18);
        QCOMPARE(Changed.count(), 1);
        QCOMPARE(Manager.uiScale(), 1.2);
        QCOMPARE(fs::pixelFont(Base, 12).pointSizeF(), 10.8);
        QCOMPARE(fs::badgeFont().pointSizeF(), 9.9);
        QCOMPARE(fs::pixelFontExact(Base, 12).pointSizeF(), 9.0);
        QCOMPARE(fs::monoFont(12).pointSizeF(), 9.0);
        Manager.setUiFontPx(32);
        QVERIFY(Tabs.height() > 32);
        QVERIFY(Keys.height() > 48);
        QVERIFY(Button->height() > 32);
    }

    void liveMonoFonts()
    {
        auto& Manager = fs::ThemeManager::instance();
        const auto Family = Manager.monoFontFamily();
        const auto Size = Manager.monoFontPx();
        const auto Restore = qScopeGuard([&] { Manager.setMonoFont(Family, Size); });
        fm::ui::TextField Field;
        fm::ui::PathEdit Path;
        fm::ui::HexBufferEditor Hex;
        Field.setMonospace(true);
        Manager.setMonoFont(u"Consolas"_s, 36);
        QCOMPARE(Field.font().pointSizeF(), 32 * 0.75);
        QCOMPARE(Path.lineEdit()->font().pointSizeF(), 33 * 0.75);
        QCOMPARE(Hex.font().pointSizeF(), 32 * 0.75);
        Field.setMonospace(false);
        Path.setMonospace(false);
        Manager.setMonoFont(u"Courier New"_s, 7);
        QCOMPARE(Hex.font().families().first(), u"Courier New"_s);
        QCOMPARE(Hex.font().pointSizeF(), 8 * 0.75);
        QCOMPARE(fs::monoFontDelta(0.5).pointSizeF(), 8.5 * 0.75);
        QCOMPARE(Field.font().family(), QApplication::font().family());
        QCOMPARE(Path.lineEdit()->font().pointSizeF(), 13 * 0.75);
    }
    void framelessInputs_data() { addDesigns(); }
    void framelessInputs()
    {
        // 틀 없음(setFrame(false))이면 테두리를 그리지 않는다 — 왼쪽 가장자리 가운데가 부모 바탕과 같다
        QFETCH(int, design);
        fs::ThemeManager::instance().setDesign(fs::Design(design));
        Host host;
        auto *framedCombo = host.add(new QComboBox);
        auto *combo = host.add(new QComboBox);
        auto *spin = host.add(new QSpinBox);
        for (QComboBox *c : {framedCombo, combo})
            c->addItem(u"항목"_s);
        combo->setFrame(false);
        spin->setFrame(false);
        host.show();
        const QColor background = shot(&host.window).pixelColor(2, 2);
        const auto edge = [](QWidget *w) { return shot(w).pixelColor(0, w->height() / 2); };
        QVERIFY2(colorDistance(edge(framedCombo), background) > 30, "틀 있는 콤보는 테두리가 있다");
        QVERIFY(colorDistance(edge(combo), background) < 12);
        QVERIFY(colorDistance(edge(spin), background) < 12);
    }

    void readOnlyInput_data() { addDesigns(); }
    void readOnlyInput()
    {
        // 읽기 전용은 고칠 수 있는 칸과 바탕이 다르다(시안1 흐린 바탕 · 시안2 창 바탕)
        QFETCH(int, design);
        fs::ThemeManager::instance().setDesign(fs::Design(design));
        Host host;
        auto *editable = host.add(new QLineEdit);
        auto *readOnly = host.add(new QLineEdit);
        readOnly->setReadOnly(true);
        auto *spin = host.add(new QSpinBox);
        spin->setReadOnly(true);
        auto *spinEditable = host.add(new QSpinBox);
        host.show();
        const auto inside = [](QWidget *w) { return shot(w).pixelColor(w->width() / 2, 4); };
        QVERIFY(colorDistance(inside(editable), inside(readOnly)) > 6);
        QVERIFY(colorDistance(inside(spinEditable), inside(spin)) > 6);
    }

    void flatPushButton_data() { addDesigns(); }
    void flatPushButton()
    {
        // 납작한 단추는 마우스를 올리기 전에는 바탕 · 테두리가 없다
        QFETCH(int, design);
        fs::ThemeManager::instance().setDesign(fs::Design(design));
        Host host;
        auto *normal = host.add(new QPushButton(u"보통"_s));
        auto *flat = host.add(new QPushButton(u"납작"_s));
        flat->setFlat(true);
        host.show();
        const QColor background = shot(&host.window).pixelColor(2, 2);
        const auto edge = [](QWidget *w) { return shot(w).pixelColor(0, w->height() / 2); };
        QVERIFY(colorDistance(edge(normal), background) > 30);
        QVERIFY(colorDistance(edge(flat), background) < 12);
    }

    void toolButtonMenus_data() { addDesigns(); }
    void toolButtonMenus()
    {
        // 분할 단추의 메뉴 칸은 디자인 폭, 드롭다운(바로 · 지연 메뉴)은 꺾쇠 자리만큼 넓다.
        // 메뉴 달린 누름 단추의 폭(PM_MenuButtonIndicator)은 Fusion 값 그대로 — 주소 줄 드라이브 단추 보드 보존.
        QFETCH(int, design);
        fs::ThemeManager::instance().setDesign(fs::Design(design));
        Host host;
        QMenu menu;
        menu.addAction(u"이름"_s);
        auto toolButton = [&](QToolButton::ToolButtonPopupMode mode, bool withMenu) {
            auto *t = host.add(new QToolButton);
            t->setText(u"보기"_s);
            t->setToolButtonStyle(Qt::ToolButtonTextOnly);
            if (withMenu)
                t->setMenu(&menu);
            t->setPopupMode(mode);
            return t;
        };
        QToolButton *plain = toolButton(QToolButton::DelayedPopup, false);
        QToolButton *instant = toolButton(QToolButton::InstantPopup, true);
        QToolButton *split = toolButton(QToolButton::MenuButtonPopup, true);
        host.show();
        QVERIFY(instant->sizeHint().width() >= plain->sizeHint().width() + 8);

        QStyleOptionToolButton opt;
        opt.initFrom(split);
        opt.rect = split->rect();
        opt.features = QStyleOptionToolButton::MenuButtonPopup | QStyleOptionToolButton::HasMenu;
        opt.subControls = QStyle::SC_ToolButton | QStyle::SC_ToolButtonMenu;
        const int menuWidth = split->style()->subControlRect(QStyle::CC_ToolButton, &opt, QStyle::SC_ToolButtonMenu, split).width();
        QCOMPARE(menuWidth, design == int(fs::Design::Watercolor) ? 13 : 16);  // 시안3은 시안1 구조

        QPushButton push(u"드라이브"_s);
        QStyleOptionButton pushOpt;
        pushOpt.initFrom(&push);
        const std::unique_ptr<QStyle> fusion(QStyleFactory::create(u"Fusion"_s));
        QCOMPARE(push.style()->pixelMetric(QStyle::PM_MenuButtonIndicator, &pushOpt, &push),
                 fusion->pixelMetric(QStyle::PM_MenuButtonIndicator, &pushOpt, &push));
    }

    void toolButtonLabelCentered_data() { addDesigns(); }
    void toolButtonLabelCentered()
    {
        QFETCH(int, design);
        auto &manager = fs::ThemeManager::instance();
        manager.setDesign(fs::Design(design));
        QToolButton button;
        QFont font = button.font();
        font.setPixelSize(18);
        button.setFont(font);
        for (const auto scheme : {fs::ThemeManager::Scheme::Light, fs::ThemeManager::Scheme::Dark}) {
            manager.setScheme(scheme);
            for (const auto direction : {Qt::LeftToRight, Qt::RightToLeft}) {
                for (const int iconSide : {12, 20}) {
                    QPixmap icon(iconSide, iconSide);
                    icon.fill(Qt::magenta);
                    QStyleOptionToolButton option;
                    option.initFrom(&button);
                    option.rect = QRect(10, 8, 200, 48);
                    option.direction = direction;
                    option.font = font;
                    option.fontMetrics = QFontMetrics(font);
                    option.icon = QIcon(icon);
                    option.iconSize = QSize(20, 20);
                    option.text = u"&MMMM"_s;
                    for (const auto mode : {Qt::ToolButtonIconOnly, Qt::ToolButtonTextOnly,
                                           Qt::ToolButtonTextBesideIcon, Qt::ToolButtonTextUnderIcon}) {
                        option.toolButtonStyle = mode;
                        for (const auto state : {QStyle::State(QStyle::State_Enabled | QStyle::State_AutoRaise),
                                                QStyle::State(QStyle::State_Enabled | QStyle::State_AutoRaise | QStyle::State_MouseOver),
                                                QStyle::State(QStyle::State_Enabled | QStyle::State_Sunken),
                                                QStyle::State(QStyle::State_Enabled | QStyle::State_On), QStyle::State()}) {
                            option.state = state;
                            for (const qreal dpr : {1.0, 1.5, 2.0}) {
                                QImage image(QSize(220, 64) * dpr, QImage::Format_ARGB32_Premultiplied);
                                image.setDevicePixelRatio(dpr);
                                image.fill(Qt::transparent);
                                QPainter painter(&image);
                                button.style()->drawControl(QStyle::CE_ToolButtonLabel, &option, &painter, &button);
                                painter.end();
                                QRect ink;
                                for (int y = 0; y < image.height(); ++y)
                                    for (int x = 0; x < image.width(); ++x)
                                        if (qAlpha(image.pixel(x, y)) > 20)
                                            ink = ink.united(QRect(x, y, 1, 1));
                                QVERIFY(!ink.isEmpty());
                                const int shift = state & (QStyle::State_Sunken | QStyle::State_On)
                                    ? button.style()->pixelMetric(QStyle::PM_ButtonShiftHorizontal, &option, &button) : 0;
                                // Fusion mirrors the pressed offset of icon/text labels in RTL.
                                const int visualShift = direction == Qt::RightToLeft
                                    && (mode == Qt::ToolButtonTextBesideIcon || mode == Qt::ToolButtonTextUnderIcon) ? -shift : shift;
                                const qreal offset = QRectF(ink).center().x() / dpr - QRectF(option.rect).center().x() - visualShift;
                                QVERIFY2(qAbs(offset) <= 2.0, qPrintable(QString("mode=%1 direction=%2 icon=%3 state=%4 offset=%5")
                                    .arg(mode).arg(direction).arg(iconSide).arg(int(state)).arg(offset)));
                            }
                        }
                    }
                }
            }
        }
        manager.setScheme(fs::ThemeManager::Scheme::Light);
    }

    void paperFluentStyle()
    {
        // 시안3: 시안1 구조를 잇는 PaperFluentStyle · Carbon 시안 컨트롤 높이 sm 32(단추 · 입력 · 탭 · 머리글), 행 22
        auto &tm = fs::ThemeManager::instance();
        tm.setDesign(fs::Design::PaperFluent);
        QStyle *style = QApplication::style();
        QVERIFY(qobject_cast<fs::PaperFluentStyle *>(style));
        QCOMPARE(qobject_cast<fs::FmStyle *>(style)->design(), fs::Design::PaperFluent);
        QVERIFY(tm.colors().isPaperFluent());
        QVERIFY(tm.colors().fillsSelection());
        QVERIFY(!tm.colors().isWatercolor());
        Host host;
        auto *button = host.add(new QPushButton(u"복사"_s));
        auto *edit = host.add(new QLineEdit);
        auto *tabs = host.add(new QTabBar);
        tabs->addTab(u"fm-core"_s);
        auto *table = host.add(new QTableWidget(3, 2));
        table->setHorizontalHeaderLabels({u"이름"_s, u"크기"_s});
        host.show();
        QCOMPARE(button->sizeHint().height(), 32);
        QCOMPARE(edit->sizeHint().height(), 32);
        QCOMPARE(tabs->sizeHint().height(), 32);
        QCOMPARE(table->horizontalHeader()->sizeHint().height(), 32);
        QStyleOptionViewItem item;
        item.initFrom(table);
        QCOMPARE(style->sizeFromContents(QStyle::CT_ItemViewItem, &item, QSize(10, 10), table).height(), 22);

        // 보통 단추는 입력칸과 같은 틀의 단색(A′) — 위아래가 같은 색, 기본 단추는 세로 워시(위가 밝다, 라이트)
        auto *primary = host.add(new QPushButton(u"확인"_s));
        fs::setButtonRole(primary, fs::ButtonRole::Primary);
        primary->show();
        QTest::qWait(20);
        const QImage image = shot(button);
        const QColor top = image.pixelColor(button->width() / 2, 3);
        const QColor bottom = image.pixelColor(button->width() / 2, button->height() - 4);
        QVERIFY2(colorDistance(top, bottom) <= 3, "보통 단추는 단색");
        const QImage primaryImage = shot(primary);
        QVERIFY2(primaryImage.pixelColor(primary->width() / 2, 3).lightness()
                     > primaryImage.pixelColor(primary->width() / 2, primary->height() - 4).lightness(),
                 "기본 단추 워시는 위가 밝다");
    }

    void menuIcons()
    {
        // 시안 12차 메뉴 그림(menu_icons.py 사전 I + HyperCompare 조각): 모르는 키는 빈 아이콘, 색은 그릴 때 테마에서 —
        // 보통 Fg · 사용 안 함 Fg3 · 삭제 Danger, 2배 화면은 벡터로 다시 그린다.
        auto &tm = fs::ThemeManager::instance();
        tm.setDesign(fs::Design::PaperFluent);
        const QStringList keys = fs::menuIconKeys();
        QVERIFY(keys.size() >= 110);
        QCOMPARE(QSet<QString>(keys.cbegin(), keys.cend()).size(), keys.size());
        for (const auto *key : {"open", "copy", "delete", "gear", "keyboard", "selinvert", "info", "hex", "git", "table"})
            QVERIFY2(fs::hasMenuIcon(QString::fromLatin1(key)), key);
        for (const QString &key : keys)
            QVERIFY2(!fs::menuIcon(key).isNull(), qPrintable(key));
        QVERIFY(fs::menuIcon(u"no-such-icon").isNull());
        QVERIFY(!fs::hasMenuIcon(u""));

        // 가장 진한 픽셀(선이 반 칸 격자에 놓여 1배에서 불투명 픽셀이 있다)
        const auto ink = [](const QIcon &icon, QIcon::Mode mode, qreal dpr = 1.0) {
            const QImage image = icon.pixmap(QSize(16, 16), dpr, mode).toImage();
            QColor best;
            for (int y = 0; y < image.height(); ++y)
                for (int x = 0; x < image.width(); ++x)
                    if (const QColor c = image.pixelColor(x, y); !best.isValid() || c.alpha() > best.alpha())
                        best = c;
            return best;
        };
        for (const auto scheme : {fs::ThemeManager::Scheme::Light, fs::ThemeManager::Scheme::Dark}) {
            tm.setScheme(scheme);
            const auto &tc = tm.colors();
            const QIcon copy = fs::menuIcon(u"copy");
            QCOMPARE(ink(copy, QIcon::Normal).alpha(), 255);
            QVERIFY(colorDistance(ink(copy, QIcon::Normal), tc[fs::Token::Fg]) <= 6);
            QVERIFY(colorDistance(ink(copy, QIcon::Disabled), tc[fs::Token::Fg3]) <= 6);
            QVERIFY(colorDistance(ink(fs::menuIcon(u"delete"), QIcon::Normal), tc[fs::Token::Danger]) <= 6);
            QVERIFY(colorDistance(ink(fs::menuIcon(u"delete"), QIcon::Disabled), tc[fs::Token::Fg3]) <= 6);
        }
        tm.setScheme(fs::ThemeManager::Scheme::Light);
        const QPixmap twice = fs::menuIcon(u"copy").pixmap(QSize(16, 16), 2.0);
        QCOMPARE(twice.size(), QSize(32, 32));
        QCOMPARE(twice.devicePixelRatio(), 2.0);
    }

    void paperMenuIconColumn()
    {
        // 시안 12차: 시안3 메뉴에 아이콘이 있으면 판 안쪽에서 아이콘 x16 · 글자 x40(시안 .mi), 아이콘이 없는 메뉴는 예전 자리.
        // 항목은 판 안쪽에서 메뉴 가로 여백만큼 들어가 시작한다.
        auto &tm = fs::ThemeManager::instance();
        tm.setDesign(fs::Design::PaperFluent);
        QMenu menu;
        // 디자인을 바꾸면 앱 스타일이 새로 만들어지므로 스타일은 쓸 때마다 다시 얻는다
        const int margin = menu.style()->pixelMetric(QStyle::PM_MenuHMargin, nullptr, &menu);
        const QColor surface = fs::themeColorsFor(&menu)[fs::Token::Surface];
        const auto draw = [&](const QString &text, const QIcon &icon, int maxIconWidth) {
            QStyleOptionMenuItem option;
            option.initFrom(&menu);
            option.state |= QStyle::State_Enabled;
            option.menuItemType = QStyleOptionMenuItem::Normal;
            option.text = text;
            option.icon = icon;
            option.maxIconWidth = maxIconWidth;
            option.font = menu.font();
            option.fontMetrics = QFontMetrics(option.font);
            option.rect = QRect(0, 0, 220, 28);
            QImage image(option.rect.size(), QImage::Format_ARGB32_Premultiplied);
            image.fill(surface);
            QPainter painter(&image);
            menu.style()->drawControl(QStyle::CE_MenuItem, &option, &painter, &menu);
            painter.end();
            return image;
        };
        // 가장 왼쪽의 진한 열(threshold: 바탕과의 색 거리)
        const auto firstInk = [&](const QImage &image, int threshold = 200) {
            for (int x = 0; x < image.width(); ++x)
                for (int y = 0; y < image.height(); ++y)
                    if (colorDistance(image.pixelColor(x, y), surface) > threshold)
                        return x;
            return -1;
        };
        // stop 그림(사각형 x 3.5)의 왼쪽 세로선은 칸 왼쪽 + 3 한 열을 꽉 채운다(반 칸 격자)
        QCOMPARE(firstInk(draw(QString(), fs::menuIcon(u"stop"), 20), 450), 16 - margin + 3);
        const int slotText = firstInk(draw(u"I"_s, {}, 20));
        QVERIFY2(slotText >= 40 - margin && slotText <= 40 - margin + 3, qPrintable(QString::number(slotText)));
        const int plainText = firstInk(draw(u"I"_s, {}, 0));
        QVERIFY2(plainText >= 33 && plainText <= 36, qPrintable(QString::number(plainText)));
        // 폭: 아이콘 칸이면 글자 자리만큼(판 안쪽 x40) 넓어진다
        QStyleOptionMenuItem sizing;
        sizing.initFrom(&menu);
        sizing.menuItemType = QStyleOptionMenuItem::Normal;
        sizing.fontMetrics = menu.fontMetrics();
        const int plainWidth = menu.style()->sizeFromContents(QStyle::CT_MenuItem, &sizing, QSize(50, 16), &menu).width();
        sizing.maxIconWidth = 20;
        const int slotWidth = menu.style()->sizeFromContents(QStyle::CT_MenuItem, &sizing, QSize(50, 16), &menu).width();
        QCOMPARE(slotWidth - plainWidth, (40 - margin) - (6 + 20 + 8));
        // 다른 디자인은 아이콘이 있어도 예전 자리
        tm.setDesign(fs::Design::Standard);
        const int standardText = firstInk(draw(u"I"_s, {}, 20));
        QVERIFY2(standardText >= 33 && standardText <= 36, qPrintable(QString::number(standardText)));
    }

    void paperQuietButton()
    {
        // 시안3 보통 단추(A′): 창 + 글자색 4 % 단색 · 테두리 --btn-line · 안쪽 그림자 선(아래 테두리 바로 위 한 줄).
        // 마우스 올림 8 % + 테두리 --fg3, 누름은 입력칸 바탕에 그림자 없음. 몸체는 위젯 높이 전체(입력칸과 아래 끝이 같다).
        auto &tm = fs::ThemeManager::instance();
        tm.setDesign(fs::Design::PaperFluent);
        const auto restore = qScopeGuard([&] { tm.setScheme(fs::ThemeManager::Scheme::Light); });
        for (const auto scheme : {fs::ThemeManager::Scheme::Light, fs::ThemeManager::Scheme::Dark}) {
            tm.setScheme(scheme);
            const fs::ThemeColors &tc = tm.colors();
            QPushButton button(u"복사"_s);
            button.ensurePolished();
            const auto paint = [&](QStyle::State state) {
                QStyleOptionButton opt;
                opt.initFrom(&button);
                opt.rect = QRect(0, 0, 80, 28);
                opt.state = state;
                QImage image(80, 28, QImage::Format_ARGB32_Premultiplied);
                image.fill(tc[fs::Token::Win]);
                QPainter p(&image);
                button.style()->drawControl(QStyle::CE_PushButtonBevel, &opt, &p, &button);
                p.end();
                return image;
            };
            const QImage normal = paint(QStyle::State_Enabled);
            const QImage hover = paint(QStyle::State_Enabled | QStyle::State_MouseOver);
            const QImage pressed = paint(QStyle::State_Enabled | QStyle::State_Sunken);
            const QString name = scheme == fs::ThemeManager::Scheme::Dark ? u"다크"_s : u"라이트"_s;
            const auto near = [&](const QColor &actual, const QColor &expected, const char *what) {
                QVERIFY2(colorDistance(actual, expected) <= 6,
                         qPrintable(u"%1 %2: %3 ≠ %4"_s.arg(name, QString::fromUtf8(what), actual.name(), expected.name())));
            };
            near(normal.pixelColor(40, 13), blend(tc[fs::Token::Win], tc[fs::Token::Fg], 0.04), "바탕");
            near(normal.pixelColor(0, 13), tc[fs::Token::BtnLine], "테두리");
            near(hover.pixelColor(40, 13), blend(tc[fs::Token::Win], tc[fs::Token::Fg], 0.08), "마우스 올림 바탕");
            near(hover.pixelColor(0, 13), tc[fs::Token::Fg3], "마우스 올림 테두리");
            near(pressed.pixelColor(40, 13), tc[fs::Token::Field], "누름 바탕");
            // 마지막 줄은 테두리(입력칸처럼 위젯 높이 전체), 그 위 한 줄은 보통 · 마우스 올림이면 그림자 선(바탕보다 어둡다),
            // 누름은 그림자 없이 바탕 그대로
            near(normal.pixelColor(40, 27), tc[fs::Token::BtnLine], "아래 테두리");
            near(hover.pixelColor(40, 27), tc[fs::Token::Fg3], "마우스 올림 아래 테두리");
            near(pressed.pixelColor(40, 27), tc[fs::Token::BtnLine], "누름 아래 테두리");
            QVERIFY2(normal.pixelColor(40, 26).lightness() < normal.pixelColor(40, 13).lightness(), qPrintable(name));
            QVERIFY2(hover.pixelColor(40, 26).lightness() < hover.pixelColor(40, 13).lightness(), qPrintable(name));
            near(pressed.pixelColor(40, 26), tc[fs::Token::Field], "누름 안쪽 아래");
        }
    }

    void toolBarSegments()
    {
        // 도구 막대에 붙은 세그먼트(시안 .seg): 칸 사이 간격 없이 붙고, 자동 올림 조각도 늘 테두리를 그린다.
        // 동작에 그림이 있으면 그림 + 글자, 없으면 글자만 — 그림을 나중에 달거나 지워도 따른다.
        auto &tm = fs::ThemeManager::instance();
        tm.setDesign(fs::Design::PaperFluent);
        const auto restore = qScopeGuard([&] { tm.setScheme(fs::ThemeManager::Scheme::Light); });
        tm.setScheme(fs::ThemeManager::Scheme::Dark);
        QToolBar bar;
        auto *preview = new QAction(u"미리보기"_s, &bar);
        auto *source = new QAction(u"소스"_s, &bar);
        auto *split = new QAction(u"나란히"_s, &bar);
        for (const auto &[action, name] : {std::pair{preview, "preview"}, std::pair{source, "source"}, std::pair{split, "split"}}) {
            action->setObjectName(QString::fromLatin1(name));
            action->setCheckable(true);
        }
        split->setChecked(true);
        bar.addAction(preview);  // 막대에 먼저 넣은 동작도 빼서 단추로 옮긴다
        QWidget *box = fm::ui::addToolBarSegments(&bar, {preview, source, split});
        QVERIFY(box);
        QCOMPARE(bar.widgetForAction(preview), nullptr);
        bar.resize(640, 48);
        bar.show();
        QVERIFY(QTest::qWaitForWindowExposed(&bar));
        auto *first = box->findChild<QToolButton *>(u"preview.segment"_s);
        auto *middle = box->findChild<QToolButton *>(u"source.segment"_s);
        auto *last = box->findChild<QToolButton *>(u"split.segment"_s);
        QVERIFY(first && middle && last);
        QCOMPARE(middle->geometry().left(), first->geometry().right() + 1);
        QCOMPARE(last->geometry().left(), middle->geometry().right() + 1);
        QVERIFY(last->isChecked());
        QCOMPARE(first->toolButtonStyle(), Qt::ToolButtonTextOnly);
        QPixmap mark(16, 16);
        mark.fill(Qt::red);
        source->setIcon(QIcon(mark));
        QCOMPARE(middle->toolButtonStyle(), Qt::ToolButtonTextBesideIcon);
        source->setIcon(QIcon());
        QCOMPARE(middle->toolButtonStyle(), Qt::ToolButtonTextOnly);
        // 꺼진 조각의 위쪽 테두리 — 자동 올림이어도 그린다(바탕 스타일은 마우스를 올리기 전에는 판이 없다)
        const QColor line = tm.colors()[fs::Token::BtnLine];
        for (const bool autoRaise : {false, true}) {
            first->setAutoRaise(autoRaise);
            const QImage shot = first->grab().toImage();
            const QColor top = shot.pixelColor(shot.width() / 2, 0);
            QVERIFY2(colorDistance(top, line) <= 24, qPrintable(u"autoRaise=%1 %2 ≠ %3"_s.arg(autoRaise).arg(top.name(), line.name())));
        }
    }

    void paperInputBorderAndChrome()
    {
        // 12-18 결정(Carbon 시안): 입력 · 단추 테두리(--btn-line) 라이트 #898876 · 다크 #74746C, 창 바탕 대비 3:1 이상.
        // 열 머리글 칸 구분선 · 아래 선은 구분선(--line)이라 머리글 워시 위에서 보인다.
        // 비활성 창 제목 표시줄은 중립(종이 + 아래 구분선), 활성은 파란 워시.
        QCOMPARE(QColor::fromRgba(fs::builtinColor(fs::Token::BtnLine, fs::Variant::Light, fs::Design::PaperFluent)),
                 QColor(u"#898876"_s));
        QCOMPARE(QColor::fromRgba(fs::builtinColor(fs::Token::BtnLine, fs::Variant::Dark, fs::Design::PaperFluent)),
                 QColor(u"#74746C"_s));
        auto &tm = fs::ThemeManager::instance();
        tm.setDesign(fs::Design::PaperFluent);
        const auto restore = qScopeGuard([&] { tm.setScheme(fs::ThemeManager::Scheme::Light); });
        for (const auto scheme : {fs::ThemeManager::Scheme::Light, fs::ThemeManager::Scheme::Dark}) {
            tm.setScheme(scheme);
            const fs::ThemeColors &tc = tm.colors();
            const QString name = scheme == fs::ThemeManager::Scheme::Dark ? u"다크"_s : u"라이트"_s;
            const auto near = [&](const QColor &actual, const QColor &expected, const char *what) {
                QVERIFY2(colorDistance(actual, expected) <= 6,
                         qPrintable(u"%1 %2: %3 ≠ %4"_s.arg(name, QString::fromUtf8(what), actual.name(), expected.name())));
            };
            const double ratio = fs::contrastRatio(tc[fs::Token::BtnLine], tc[fs::Token::Win]);
            QVERIFY2(ratio >= 3.0, qPrintable(u"%1 테두리 대비 %2:1"_s.arg(name).arg(ratio, 0, 'f', 2)));

            // 입력 칸 테두리
            QLineEdit edit;
            edit.ensurePolished();
            QStyleOptionFrame frame;
            frame.initFrom(&edit);
            frame.rect = QRect(0, 0, 120, 28);
            frame.lineWidth = 1;
            frame.state = QStyle::State_Enabled;
            QImage input(120, 28, QImage::Format_ARGB32_Premultiplied);
            input.fill(tc[fs::Token::Win]);
            QPainter inputPainter(&input);
            edit.style()->drawPrimitive(QStyle::PE_PanelLineEdit, &frame, &inputPainter, &edit);
            inputPainter.end();
            near(input.pixelColor(0, 14), tc[fs::Token::BtnLine], "입력 테두리");

            // 열 머리글 칸 구분선 · 아래 선
            QStyleOptionHeader header;
            header.initFrom(&edit);
            header.rect = QRect(0, 0, 80, 24);
            header.orientation = Qt::Horizontal;
            header.position = QStyleOptionHeader::Middle;
            header.state = QStyle::State_Enabled | QStyle::State_Horizontal;
            QImage section(80, 24, QImage::Format_ARGB32_Premultiplied);
            section.fill(tc[fs::Token::Surface]);
            QPainter headerPainter(&section);
            edit.style()->drawControl(QStyle::CE_HeaderSection, &header, &headerPainter, &edit);
            headerPainter.end();
            near(section.pixelColor(79, 10), tc[fs::Token::Line], "머리글 칸 구분선");
            near(section.pixelColor(40, 23), tc[fs::Token::Line], "머리글 아래 선");
            QVERIFY2(colorDistance(section.pixelColor(79, 10), section.pixelColor(40, 10)) >= 20, qPrintable(name));

            // 창 제목 표시줄: 비활성은 종이 + 아래 구분선 + 보조 글자, 활성은 파란 워시
            QWidget window;
            auto *layout = new QVBoxLayout(&window);
            layout->setContentsMargins(0, 0, 0, 0);
            auto *chrome = new fm::ui::WindowChrome(&window, &window);
            layout->addWidget(chrome);
            layout->addStretch();
            window.setWindowTitle(u"제목"_s);
            window.resize(480, 160);
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QWidget other;
            other.resize(120, 80);
            other.show();
            other.activateWindow();
            QVERIFY(QTest::qWaitForWindowActive(&other));
            QTRY_VERIFY(!window.isActiveWindow());
            QImage bar = shot(chrome);
            near(bar.pixelColor(bar.width() / 2, 4), tc[fs::Token::Surface], "비활성 제목 바탕");
            near(bar.pixelColor(bar.width() / 2, bar.height() - 1), tc[fs::Token::Line], "비활성 제목 아래 선");
            window.activateWindow();
            QVERIFY(QTest::qWaitForWindowActive(&window));
            bar = shot(chrome);
            QVERIFY2(colorDistance(bar.pixelColor(bar.width() / 2, 4), tc[fs::Token::Surface]) > 60,
                     qPrintable(u"%1 활성 제목은 워시: %2"_s.arg(name, bar.pixelColor(bar.width() / 2, 4).name())));
        }
    }

    void paperTextToolButtonHeight()
    {
        // 시안3 글자 도구 단추는 누름 단추 · 입력칸과 같은 32(Carbon 시안 sm) — 글꼴을 키워도 누름 단추와 같은 높이.
        // 아이콘만 있는 도구 단추도 32.
        fs::ThemeManager::instance().setDesign(fs::Design::PaperFluent);
        Host host;
        auto *push = host.add(new QPushButton(u"파일 작업 0 · 응답 필요 0"_s));
        QMenu menu;
        menu.addAction(u"환경 설정"_s);
        auto *tool = host.add(new QToolButton);
        tool->setText(u"설정"_s);
        tool->setMenu(&menu);
        tool->setPopupMode(QToolButton::InstantPopup);
        auto *iconOnly = host.add(new QToolButton);
        QPixmap pixmap(16, 16);
        pixmap.fill(Qt::magenta);
        iconOnly->setIcon(QIcon(pixmap));
        auto *edit = host.add(new QLineEdit);
        host.show();
        QCOMPARE(edit->sizeHint().height(), 32);
        QCOMPARE(push->sizeHint().height(), 32);
        QCOMPARE(tool->sizeHint().height(), 32);
        QCOMPARE(iconOnly->sizeHint().height(), 32);
        QFont big = host.window.font();
        big.setPointSize(20);
        host.window.setFont(big);
        QTest::qWait(20);
        QVERIFY(push->sizeHint().height() > 32);
        QCOMPARE(tool->sizeHint().height(), push->sizeHint().height());
    }

    void paperCarbonSkeleton()
    {
        // Carbon 시안(12-19 결정 1 · 2): 종이색만 메뉴 항목 32 · 대화상자 머리 배지 32 · 제목 20/28 · 카드 머리 40.
        // 다른 디자인은 예전 값(메뉴 28 · 배지 40 · 카드 36)을 그대로 둔다.
        for (const auto design : {fs::Design::PaperFluent, fs::Design::Standard}) {
            const bool paper = design == fs::Design::PaperFluent;
            fs::ThemeManager::instance().setDesign(design);
            Host host;
            auto *header = host.add(new fm::ui::DialogHeader);
            header->setGlyph(fm::ui::glyph::Folder);
            header->setTitle(u"복사"_s);
            auto *card = host.add(new fm::ui::Card(u"기본 보기"_s));
            host.show();
            QTest::qWait(20);
            QCOMPARE(header->sizeHint().height(), paper ? 32 : 40);
            header->setSubtitle(u"1개 항목 · C:\\Projects"_s);
            const int titleLine = std::max(28, QFontMetrics(fs::pixelFont(header->font(), 20)).height());
            const int subtitleLine = std::max(16, QFontMetrics(fs::pixelFont(header->font(), 12)).height());
            QCOMPARE(header->sizeHint().height(), paper ? titleLine + 2 + subtitleLine : 40);
            QCOMPARE(card->headerHeight(), paper ? 40 : 36);
            QMenu menu;
            QStyleOptionMenuItem item;
            item.initFrom(&menu);
            item.menuItemType = QStyleOptionMenuItem::Normal;
            item.text = u"열기\tCtrl+O"_s;
            item.fontMetrics = menu.fontMetrics();
            QCOMPARE(menu.style()->sizeFromContents(QStyle::CT_MenuItem, &item, QSize(60, 16), &menu).height(), paper ? 32 : 28);
        }
        fs::ThemeManager::instance().setDesign(fs::Design::PaperFluent);
    }

    void paperMainBands()
    {
        // Carbon 시안 SPEC 8: 메뉴 막대 항목 32(좌우 12) · 막대 = 항목 높이 · 패널 상태 24 · 드라이브 단추 xs 24 ·
        // 전체 경로 칸 xs 24(12 px). 표준 디자인은 예전 값.
        for (const auto design : {fs::Design::PaperFluent, fs::Design::Standard}) {
            const bool paper = design == fs::Design::PaperFluent;
            fs::ThemeManager::instance().setDesign(design);
            fm::ui::MenuBar bar;
            bar.setNativeMenuBar(false);
            bar.addMenu(u"파일(&F)"_s);
            bar.show();
            QVERIFY(QTest::qWaitForWindowExposed(&bar));
            const QRect item = bar.actionGeometry(bar.actions().front());
            QCOMPARE(item.height(), paper ? 32 : std::max(24, bar.fontMetrics().height() + 4));
            if (paper) {
                QCOMPARE(item.left(), 8);
                QCOMPARE(bar.sizeHint().height(), 32);
            }
            fm::ui::PanelStatusBar status;
            QCOMPARE(status.sizeHint().height(), paper ? 24 : 26);
            fm::ui::DriveButton drive;
            drive.setText(u"C:"_s);
            QCOMPARE(drive.sizeHint().height(), paper ? 24 : 26);
            fm::ui::BreadcrumbBar path;
            path.SetFullPathMode(true);
            QCOMPARE(path.PathPx(), paper ? 12 : 13);
            QCOMPARE(path.sizeHint().height(), paper ? 24 : std::max(26, QFontMetrics(fs::pixelFont(path.font(), 13)).height() + 8));
        }
        fs::ThemeManager::instance().setDesign(fs::Design::PaperFluent);
    }

    void breadcrumbFailedTail()
    {
        // 열지 못한 위치(Carbon 시안 er-01 .crumb b): 마지막 조각만 --danger, 앞 조각 · 꺼진 상태는 그대로. 접근성 설명은 켤 때만.
        fs::ThemeManager::instance().setDesign(fs::Design::PaperFluent);
        fm::ui::BreadcrumbBar path;
        path.SetFullPathMode(true);
        path.setFullPath(u"C:\\Projects\\HyperCommander\\없는 폴더"_s);
        path.resize(520, path.sizeHint().height());
        const auto danger = fs::themeColorsFor(&path)[fs::Token::Danger];
        const auto countDanger = [&] {
            const QImage image = path.grab().toImage();
            int count = 0;
            for (int y = 0; y < image.height(); ++y)
                for (int x = 0; x < image.width(); ++x) {
                    const QColor c = image.pixelColor(x, y);
                    if (std::abs(c.red() - danger.red()) + std::abs(c.green() - danger.green()) + std::abs(c.blue() - danger.blue()) < 24)
                        ++count;
                }
            return count;
        };
        QVERIFY(!path.tailError());
        QCOMPARE(countDanger(), 0);
        path.setTailError(true, u"열지 못한 위치"_s);
        QVERIFY(path.tailError());
        QCOMPARE(path.accessibleDescription(), u"열지 못한 위치"_s);
        QVERIFY(countDanger() > 10);
        path.setTailError(false);
        QVERIFY(path.accessibleDescription().isEmpty());
        QCOMPARE(countDanger(), 0);
    }

    void paperDialogButtonOrder()
    {
        // Carbon 시안 바닥 줄(.df): [보조] 빈칸 [취소 · 적용 · 확인(주)]. 예 · 아니요 상자는 Windows 순서 그대로.
        // 기본 단추는 순서와 상관없이 확인. 표준 디자인으로 바꾸면 Windows 순서(확인 · 취소 · 적용)로 돌아온다.
        fs::ThemeManager::instance().setDesign(fs::Design::PaperFluent);
        QDialog dialog;
        auto *layout = new QVBoxLayout(&dialog);
        auto *editor = new QLineEdit(&dialog);  // 본문 마지막 칸
        layout->addWidget(editor);
        auto *box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::Apply
                                             | QDialogButtonBox::RestoreDefaults,
                                         &dialog);
        layout->addWidget(box);
        dialog.resize(560, 80);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        QTest::qWait(20);
        const auto x = [&](QDialogButtonBox::StandardButton which) { return box->button(which)->geometry().x(); };
        const auto order = [&] {
            return u"기본값 %1 · 취소 %2 · 적용 %3 · 확인 %4"_s.arg(x(QDialogButtonBox::RestoreDefaults)).arg(x(QDialogButtonBox::Cancel))
                .arg(x(QDialogButtonBox::Apply)).arg(x(QDialogButtonBox::Ok));
        };
        QVERIFY2(x(QDialogButtonBox::RestoreDefaults) < x(QDialogButtonBox::Cancel), qPrintable(order()));
        QVERIFY2(x(QDialogButtonBox::Cancel) < x(QDialogButtonBox::Apply), qPrintable(order()));
        QVERIFY2(x(QDialogButtonBox::Apply) < x(QDialogButtonBox::Ok), qPrintable(order()));
        QVERIFY(box->button(QDialogButtonBox::Ok)->isDefault());
        // 기본값과 취소 사이는 빈칸(보조 단추는 왼쪽 끝)
        QVERIFY2(x(QDialogButtonBox::Cancel) - box->button(QDialogButtonBox::RestoreDefaults)->geometry().right() > 100, qPrintable(order()));
        // Tab 순서는 보이는 순서: 본문 마지막 칸 → 기본값 → 취소 → 적용 → 확인. 처음 포커스는 본문 칸, 기본 단추는 확인.
        const auto nextTab = [](QWidget *from) {
            QWidget *w = from;
            do
                w = w->nextInFocusChain();
            while (w != from && !(w->focusPolicy() & Qt::TabFocus));
            return w;
        };
        QCOMPARE(nextTab(editor), static_cast<QWidget *>(box->button(QDialogButtonBox::RestoreDefaults)));
        QCOMPARE(nextTab(box->button(QDialogButtonBox::RestoreDefaults)), static_cast<QWidget *>(box->button(QDialogButtonBox::Cancel)));
        QCOMPARE(nextTab(box->button(QDialogButtonBox::Cancel)), static_cast<QWidget *>(box->button(QDialogButtonBox::Apply)));
        QCOMPARE(nextTab(box->button(QDialogButtonBox::Apply)), static_cast<QWidget *>(box->button(QDialogButtonBox::Ok)));
        dialog.activateWindow();
        if (QTest::qWaitForWindowActive(&dialog)) {
            QTRY_COMPARE(QApplication::focusWidget(), static_cast<QWidget *>(editor));
            QTest::keyClick(editor, Qt::Key_Tab);
            QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(box->button(QDialogButtonBox::RestoreDefaults)));
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
            QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(box->button(QDialogButtonBox::Cancel)));
        }
        // 나중에 더한 동작 단추도 왼쪽 묶음으로
        QPushButton *action = box->addButton(u"동작"_s, QDialogButtonBox::ActionRole);
        QTest::qWait(20);
        QTRY_VERIFY2(action->geometry().x() < x(QDialogButtonBox::Cancel), qPrintable(order()));
        QVERIFY2(x(QDialogButtonBox::Apply) < x(QDialogButtonBox::Ok), qPrintable(order()));
        QCOMPARE(nextTab(action), static_cast<QWidget *>(box->button(QDialogButtonBox::Cancel)));

        // 본문에 입력이 없으면 처음 포커스는 지금처럼 기본 단추(확인) — 사슬 맨 앞이 취소가 되어도 QDialog 가 기본 단추를 고른다
        QDialog plain;
        auto *plainLayout = new QVBoxLayout(&plain);
        auto *plainBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &plain);
        plainLayout->addWidget(plainBox);
        plain.show();
        QVERIFY(QTest::qWaitForWindowExposed(&plain));
        plain.activateWindow();
        if (QTest::qWaitForWindowActive(&plain)) {
            QVERIFY(plainBox->button(QDialogButtonBox::Cancel)->geometry().x() < plainBox->button(QDialogButtonBox::Ok)->geometry().x());
            QTRY_COMPARE(QApplication::focusWidget(), static_cast<QWidget *>(plainBox->button(QDialogButtonBox::Ok)));
        }
        plain.hide();

        QDialogButtonBox yesNo(QDialogButtonBox::Yes | QDialogButtonBox::No);
        yesNo.resize(320, 40);
        yesNo.show();
        QVERIFY(QTest::qWaitForWindowExposed(&yesNo));
        QTest::qWait(20);
        QVERIFY(yesNo.button(QDialogButtonBox::Yes)->geometry().x() < yesNo.button(QDialogButtonBox::No)->geometry().x());

        fs::ThemeManager::instance().setDesign(fs::Design::Standard);
        QTest::qWait(20);
        QTRY_VERIFY2(x(QDialogButtonBox::Ok) < x(QDialogButtonBox::Cancel), qPrintable(order()));
        fs::ThemeManager::instance().setDesign(fs::Design::PaperFluent);
        QTest::qWait(20);
        QTRY_VERIFY2(x(QDialogButtonBox::Apply) < x(QDialogButtonBox::Ok), qPrintable(order()));
    }

    void paperInactiveTabFill()
    {
        // 시안 9b(4차): 종이색 QTabBar(대화상자 · 설정)의 비활성 탭 = --tabq(창 + 글자색 6 %) 채움 + 위 모서리 4, 탭 사이 2 px 틈.
        // 선택 탭 = 목록 바탕 + 아래 2 px 밑줄(그대로).
        auto &tm = fs::ThemeManager::instance();
        tm.setDesign(fs::Design::PaperFluent);
        const fs::ThemeColors &tc = tm.colors();
        QTabBar bar;
        bar.addTab(u"공통"_s);
        bar.addTab(u"복사 · 이동"_s);
        bar.setCurrentIndex(0);
        bar.show();
        QVERIFY(QTest::qWaitForWindowExposed(&bar));
        QStyleOptionTab measure;
        measure.initFrom(&bar);
        measure.shape = bar.shape();
        measure.text = u"공통"_s;
        const QSize plain = bar.style()->sizeFromContents(QStyle::CT_TabBarTab, &measure, QSize(40, 20), nullptr);
        const QSize withGap = bar.style()->sizeFromContents(QStyle::CT_TabBarTab, &measure, QSize(40, 20), &bar);
        QCOMPARE(withGap.width(), plain.width() + 2);
        const auto paint = [&](QStyle::State state) {
            QStyleOptionTab opt;
            opt.initFrom(&bar);
            opt.shape = bar.shape();
            opt.rect = QRect(0, 0, 80, 32);
            opt.state = state;
            QImage image(80, 32, QImage::Format_ARGB32_Premultiplied);
            image.fill(tc[fs::Token::Win]);
            QPainter p(&image);
            bar.style()->drawControl(QStyle::CE_TabBarTabShape, &opt, &p, &bar);
            p.end();
            return image;
        };
        const QColor win = tc[fs::Token::Win];
        const QImage inactive = paint(QStyle::State_Enabled);
        const QImage selected = paint(QStyle::State_Enabled | QStyle::State_Selected);
        QVERIFY2(colorDistance(inactive.pixelColor(40, 16), blend(win, tc[fs::Token::Fg], 0.06)) <= 6, qPrintable(inactive.pixelColor(40, 16).name()));
        QVERIFY2(colorDistance(inactive.pixelColor(0, 0), win) <= 6, "위 모서리 4 는 둥글다");
        QVERIFY2(colorDistance(inactive.pixelColor(79, 16), win) <= 6, "탭 사이 틈");
        QVERIFY2(colorDistance(selected.pixelColor(40, 16), tc[fs::Token::Surface]) <= 6, "선택 탭 바탕");
        QVERIFY2(colorDistance(selected.pixelColor(40, 31), tc[fs::Token::Accent]) <= 12, "선택 탭 밑줄");
        QVERIFY2(colorDistance(selected.pixelColor(79, 16), win) <= 6, "선택 탭 뒤 틈");

        // fmdock 영역 탭(fmDockTab, 시안 9b · 9c .dtab)도 비활성이면 --tabq 채움 + 위 모서리 4(틈은 탭 줄이 둔다).
        // 표시가 없는 탭 모양 위젯(자동 숨김 사이드바 탭)은 마우스 올림 겹침만 — 평소엔 비어 있다.
        const auto paintOn = [&](QWidget *host, QStyle::State state) {
            QStyleOptionTab opt;
            opt.initFrom(host);
            opt.shape = QTabBar::RoundedNorth;
            opt.rect = QRect(0, 0, 80, 32);
            opt.state = state;
            QImage image(80, 32, QImage::Format_ARGB32_Premultiplied);
            image.fill(win);
            QPainter p(&image);
            host->style()->drawControl(QStyle::CE_TabBarTabShape, &opt, &p, host);
            p.end();
            return image;
        };
        QWidget dockTab;
        dockTab.setProperty(fs::props::kDockTab, true);
        QWidget sideTab;
        const QImage dockInactive = paintOn(&dockTab, QStyle::State_Enabled);
        QVERIFY2(colorDistance(dockInactive.pixelColor(40, 16), blend(win, tc[fs::Token::Fg], 0.06)) <= 6, qPrintable(dockInactive.pixelColor(40, 16).name()));
        QVERIFY2(colorDistance(dockInactive.pixelColor(78, 16), blend(win, tc[fs::Token::Fg], 0.06)) <= 6, "도크 탭은 몸 안에 틈을 두지 않는다");
        QVERIFY2(colorDistance(dockInactive.pixelColor(0, 0), win) <= 6, "도크 탭 위 모서리 4");
        QVERIFY2(colorDistance(paintOn(&dockTab, QStyle::State_Enabled | QStyle::State_MouseOver).pixelColor(40, 16), blend(win, tc[fs::Token::Fg], 0.10)) <= 6,
                 "도크 탭 마우스 올림 10 %");
        QVERIFY2(colorDistance(paintOn(&dockTab, QStyle::State_Enabled | QStyle::State_Selected).pixelColor(40, 16), tc[fs::Token::Surface]) <= 6,
                 "도크 선택 탭 바탕");
        QVERIFY2(colorDistance(paintOn(&sideTab, QStyle::State_Enabled).pixelColor(40, 16), win) <= 6, "표시 없는 탭 모양은 비어 있다");
    }

    void paperHeaderRowAlignment()
    {
        // 메뉴 막대 오른쪽 줄(찾기 칸 · 파일 작업 · 설정)을 같은 높이 줄에 세로 가운데로 놓으면 위아래가 같다
        fs::ThemeManager::instance().setDesign(fs::Design::PaperFluent);
        QWidget row;
        auto *layout = new QHBoxLayout(&row);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(4);
        auto *find = new fm::ui::FindBox;
        layout->addWidget(find);
        auto *jobs = new fm::ui::Button(u"파일 작업 0 · 응답 필요 0"_s);
        jobs->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        layout->addWidget(jobs, 0, Qt::AlignVCenter);
        QMenu menu;
        menu.addAction(u"환경 설정"_s);
        auto *settings = new QToolButton;
        settings->setText(u"설정"_s);
        settings->setMenu(&menu);
        settings->setPopupMode(QToolButton::InstantPopup);
        settings->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        layout->addWidget(settings, 0, Qt::AlignVCenter);
        row.resize(640, 32);
        row.show();
        QVERIFY(QTest::qWaitForWindowExposed(&row));
        QTest::qWait(20);
        const QString geometry = u"find %1 jobs %2 settings %3"_s.arg(QDebug::toString(find->geometry()), QDebug::toString(jobs->geometry()),
                                                                       QDebug::toString(settings->geometry()));
        qInfo().noquote() << geometry;
        for (const QWidget *button : {static_cast<QWidget *>(jobs), static_cast<QWidget *>(settings)}) {
            QVERIFY2(button->geometry().top() == find->geometry().top(), qPrintable(geometry));
            QVERIFY2(button->height() == find->height(), qPrintable(geometry));
        }
    }

    void panelTabNewTabButton_data() { addDesigns(); }
    void panelTabNewTabButton()
    {
        // 새 탭 단추는 탭 수와 상관없이 마지막 탭 바로 뒤 — 스크롤 단추를 켠 QTabBar의 최소 폭(단추 × 2 + 75)이
        // 탭 폭 합보다 넓어도 빈 칸이 생기지 않는다. 보이는 간격: 시안1 · 3 4, 시안2 6.
        // 탭이 넘치면 새 탭 단추는 줄 오른쪽 끝에 머물고 스크롤 단추가 나온다.
        QFETCH(int, design);
        fs::ThemeManager::instance().setDesign(fs::Design(design));
        const bool wc = design == int(fs::Design::Watercolor);
        const bool paper = design == int(fs::Design::PaperFluent);
        QWidget window;
        auto *layout = new QVBoxLayout(&window);
        layout->setContentsMargins(0, 0, 0, 0);
        auto *strip = new fm::ui::PanelTabStrip;
        layout->addWidget(strip);
        layout->addStretch(1);
        window.resize(480, 120);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTabBar *bar = strip->tabBar();
        QToolButton *add = strip->newTabButton();
        const QStringList names{u"Comics"_s, u"D:\\"_s, u"Downloads"_s, u"프로젝트"_s, u"사진"_s, u"Backup"_s};
        for (int count = 1; count <= 3; ++count) {
            bar->addTab(names.at(count - 1));
            QTest::qWait(20);
            const QRect last = bar->tabRect(count - 1).translated(bar->geometry().topLeft());
            const int shapeRight = last.right() + 1 - (paper ? 2 : 0);  // 시안3 탭은 오른쪽 틈 2를 품는다
            QVERIFY2(add->geometry().left() - shapeRight == (wc ? 6 : 4),
                     qPrintable(u"탭 %1개: 탭 끝 %2 · 새 탭 %3"_s.arg(count).arg(shapeRight).arg(add->geometry().left())));
            QCOMPARE(bar->width(), bar->sizeHint().width());
        }
        window.resize(300, 120);
        for (int i = 3; i < names.size(); ++i)
            bar->addTab(names.at(i));
        QTest::qWait(30);
        QVERIFY(bar->sizeHint().width() > bar->width());
        QCOMPARE(add->geometry().right(), strip->width() - (wc ? 4 : 8) - 1);
        bool scrollShown = false;
        for (const QToolButton *b : bar->findChildren<QToolButton *>())
            scrollShown = scrollShown || b->isVisible();
        QVERIFY2(scrollShown, "탭이 넘치면 스크롤 단추가 보인다");
    }

    void panelTabPaperShape()
    {
        // 시안3 파일 패널 탭: 비활성 탭은 창 + 글자색 6 %로 채우고 선택 탭보다 3 px 낮다. 탭 사이 2 px은 창 바탕.
        auto &tm = fs::ThemeManager::instance();
        tm.setDesign(fs::Design::PaperFluent);
        const fs::ThemeColors &tc = tm.colors();
        QWidget window;
        auto *layout = new QVBoxLayout(&window);
        layout->setContentsMargins(0, 0, 0, 0);
        auto *strip = new fm::ui::PanelTabStrip;
        layout->addWidget(strip);
        layout->addStretch(1);
        QTabBar *bar = strip->tabBar();
        bar->addTab(u"Comics"_s);
        bar->addTab(u"D:\\"_s);
        bar->setCurrentIndex(1);
        window.resize(480, 120);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        // 탭 모양은 상태를 정해 직접 그린다(화면 없는 실행에서는 마우스 올림 탭을 고를 수 없다)
        const auto paint = [&](QStyle::State state) {
            QStyleOptionTab opt;
            opt.initFrom(bar);
            opt.shape = bar->shape();
            opt.rect = QRect(0, 0, 80, 30);
            opt.state = state;
            QImage image(80, 30, QImage::Format_ARGB32_Premultiplied);
            image.fill(tc[fs::Token::Win]);
            QPainter p(&image);
            bar->style()->drawControl(QStyle::CE_TabBarTabShape, &opt, &p, bar);
            p.end();
            return image;
        };
        const QImage inactive = paint(QStyle::State_Enabled);
        const QImage hover = paint(QStyle::State_Enabled | QStyle::State_MouseOver);
        const QImage selected = paint(QStyle::State_Enabled | QStyle::State_Selected);
        const QColor win = tc[fs::Token::Win];
        const auto near = [](const QColor &actual, const QColor &expected, const char *what) {
            QVERIFY2(colorDistance(actual, expected) <= 6,
                     qPrintable(u"%1: %2 ≠ %3"_s.arg(QString::fromUtf8(what), actual.name(), expected.name())));
        };
        near(inactive.pixelColor(20, 20), blend(win, tc[fs::Token::Fg], 0.06), "비활성 탭 바탕");
        near(inactive.pixelColor(20, 4), blend(win, tc[fs::Token::Fg], 0.06), "비활성 탭 윗부분(3 px 아래)");
        near(inactive.pixelColor(20, 1), win, "낮춘 3 px 위는 창 바탕");
        near(inactive.pixelColor(79, 20), win, "탭 사이 틈");
        near(hover.pixelColor(20, 20), blend(win, tc[fs::Token::Fg], 0.10), "마우스 올림 비활성 탭");
        near(selected.pixelColor(40, 10), tc[fs::Token::Surface], "선택 탭 바탕");
        near(selected.pixelColor(0, 15), tc[fs::Token::Line], "선택 탭 왼쪽 선");
        near(selected.pixelColor(77, 15), tc[fs::Token::Line], "선택 탭 오른쪽 선(틈 앞)");
        near(selected.pixelColor(40, 0), tc[fs::Token::Line], "선택 탭 위 선");
        near(selected.pixelColor(79, 15), win, "선택 탭 뒤 틈");
        // 새 탭 단추는 비활성 탭 높이(27)로 밑선에 붙는다
        QCOMPARE(strip->newTabButton()->height(), 27);
        QCOMPARE(strip->newTabButton()->geometry().bottom(), strip->height() - 1);
        // 실제 탭 막대에서도 비활성 탭은 위 3 px이 비어 있다
        QTest::qWait(20);
        const QImage image = shot(strip);
        const QRect first = bar->tabRect(0).translated(bar->geometry().topLeft());
        near(image.pixelColor(first.left() + 6, first.top() + 1), win, "실제 비활성 탭 위 3 px");
        QVERIFY2(colorDistance(image.pixelColor(first.left() + 6, first.bottom() - 6), win) >= 10, "실제 비활성 탭은 채워진다");
    }

    void panelTabGlyphs()
    {
        // 위치 종류 아이콘: 탭을 옮기거나 지워도 따라가고, 시안3에서만 탭 아이콘으로 보인다.
        // 색은 그릴 때 테마에서 — 비활성 Fg3 · 선택 Fg2 · 채운 폴더 --folder.
        auto &tm = fs::ThemeManager::instance();
        tm.setDesign(fs::Design::PaperFluent);
        fm::ui::PanelTabStrip strip;
        QTabBar *bar = strip.tabBar();
        bar->addTab(u"Comics"_s);
        bar->addTab(u"D:\\"_s);
        strip.setTabGlyph(0, fs::Glyph::Network);
        strip.setTabGlyph(1, fs::Glyph::Drive);
        QVERIFY(!bar->tabIcon(0).isNull());
        bar->moveTab(0, 1);
        QCOMPARE(strip.tabGlyph(0), fs::Glyph::Drive);
        QCOMPARE(strip.tabGlyph(1), fs::Glyph::Network);
        bar->insertTab(0, u"Downloads"_s);
        QCOMPARE(strip.tabGlyph(0), fs::Glyph::None);
        QVERIFY(bar->tabIcon(0).isNull());
        bar->removeTab(1);
        QCOMPARE(strip.tabGlyph(1), fs::Glyph::Network);
        tm.setDesign(fs::Design::Watercolor);
        QVERIFY2(bar->tabIcon(1).isNull(), "시안2는 글자만");
        tm.setDesign(fs::Design::PaperFluent);
        QVERIFY(!bar->tabIcon(1).isNull());

        const fs::ThemeColors &tc = tm.colors();
        const QIcon drive = fs::tabGlyphIcon(fs::Glyph::Drive);
        QVERIFY(colorDistance(inkOf(drive, QIcon::Normal, QIcon::Off), tc[fs::Token::Fg3]) <= 12);
        QVERIFY(colorDistance(inkOf(drive, QIcon::Normal, QIcon::On), tc[fs::Token::Fg2]) <= 12);
        QVERIFY(colorDistance(inkOf(fs::tabGlyphIcon(fs::Glyph::Folder), QIcon::Normal, QIcon::Off), tc[fs::Token::Folder]) <= 12);
        QVERIFY(!fs::tabGlyphIcon(fs::Glyph::Network).isNull());
    }

    void paperFluentTokens()
    {
        // 보드 값 · 대비 9조합(선택 행은 흰 글자 기준)이 세 변형 모두 4.5:1 이상
        QCOMPARE(QColor::fromRgba(fs::builtinColor(fs::Token::Surface, fs::Variant::Light, fs::Design::PaperFluent)),
                 QColor(u"#FBFBF7"_s));
        QCOMPARE(QColor::fromRgba(fs::builtinColor(fs::Token::Sel, fs::Variant::Light, fs::Design::PaperFluent)),
                 QColor(u"#2F63BD"_s));
        for (const fs::Variant v : {fs::Variant::Light, fs::Variant::Dark, fs::Variant::Navy}) {
            const fs::ThemeColors tc(v, fs::Design::PaperFluent);
            for (const fs::ContrastResult &c : fs::checkContrast(tc))
                QVERIFY2(c.passes, qPrintable(u"%1 %2 %3:1"_s.arg(fs::variantLabel(v), c.label).arg(c.ratio, 0, 'f', 2)));
        }
        // 남색은 시안2 · 시안3에 있고 시안1은 다크로 대신한다
        auto &tm = fs::ThemeManager::instance();
        tm.setScheme(fs::ThemeManager::Scheme::Dark);
        tm.setDarkTone(fs::ThemeManager::DarkTone::Navy);
        tm.setDesign(fs::Design::PaperFluent);
        QCOMPARE(tm.effectiveVariant(), fs::Variant::Navy);
        tm.setDesign(fs::Design::Standard);
        QCOMPARE(tm.effectiveVariant(), fs::Variant::Dark);
        tm.setDarkTone(fs::ThemeManager::DarkTone::Gray);
        tm.setScheme(fs::ThemeManager::Scheme::Light);
        QCOMPARE(fs::designFromKey(u"PaperFluent"_s), fs::Design::PaperFluent);
        QCOMPARE(fs::designFromKey(u"3"_s), fs::Design::PaperFluent);
        QCOMPARE(fs::designFromKey(u"?"_s, fs::Design::Watercolor), fs::Design::Watercolor);
        QCOMPARE(fs::designKey(fs::Design::PaperFluent), u"paperfluent"_s);
    }

    void groupBoxTitle_data() { addDesigns(); }
    void groupBoxTitle()
    {
        // 제목 정렬(setAlignment) · 오른쪽에서 왼쪽 · 납작(setFlat)
        QFETCH(int, design);
        fs::ThemeManager::instance().setDesign(fs::Design(design));
        Host host;
        auto *centered = host.add(new QGroupBox(u"가운데 제목"_s));
        centered->setAlignment(Qt::AlignHCenter);
        auto *rtl = host.add(new QGroupBox(u"앞쪽 제목"_s));
        rtl->setCheckable(true);
        rtl->setLayoutDirection(Qt::RightToLeft);
        auto *flat = host.add(new QGroupBox(u"납작"_s));
        flat->setFlat(true);
        for (QGroupBox *gb : {centered, rtl, flat})
            new QVBoxLayout(gb);
        host.show();

        const auto subRect = [](QGroupBox *gb, QStyle::SubControl sc) {
            QStyleOptionGroupBox opt;
            opt.initFrom(gb);
            opt.text = gb->title();
            opt.textAlignment = gb->alignment();
            opt.features = gb->isFlat() ? QStyleOptionFrame::Flat : QStyleOptionFrame::None;
            opt.subControls = QStyle::SC_GroupBoxFrame | QStyle::SC_GroupBoxLabel
                              | (gb->isCheckable() ? QStyle::SC_GroupBoxCheckBox : QStyle::SC_None);
            return gb->style()->subControlRect(QStyle::CC_GroupBox, &opt, sc, gb);
        };
        const QRect label = subRect(centered, QStyle::SC_GroupBoxLabel);
        QVERIFY2(qAbs(label.center().x() - centered->rect().center().x()) <= 1, "가운데 제목");
        // 오른쪽에서 왼쪽: 체크 상자가 글자 오른쪽, 둘 다 오른쪽 끝에 붙는다
        const QRect check = subRect(rtl, QStyle::SC_GroupBoxCheckBox);
        const QRect rtlLabel = subRect(rtl, QStyle::SC_GroupBoxLabel);
        QVERIFY(check.left() > rtlLabel.left());
        // 시안3은 제목 띠 안쪽 16 px에서 끝난다(Carbon 시안 카드 머리 .ch 좌우 여백 16)
        QCOMPARE(check.right(), rtl->rect().right() - (design == int(fs::Design::PaperFluent) ? 16 : 0));
        // 납작: 안쪽 영역이 좌우 끝까지
        QCOMPARE(subRect(flat, QStyle::SC_GroupBoxContents).left(), 0);
    }

    void comboPopupSeparator_data() { addDesigns(); }
    void comboPopupSeparator()
    {
        // 펼친 목록의 구분선(insertSeparator)은 폭 전체 — 가운데 짧은 선이 아니다
        QFETCH(int, design);
        fs::ThemeManager::instance().setDesign(fs::Design(design));
        Host host;
        auto *combo = host.add(new QComboBox);
        combo->addItems({u"첫째"_s, u"둘째"_s});
        combo->insertSeparator(1);
        host.show();
        QImage image(200, 9, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::white);
        QPainter p(&image);
        QStyleOption opt;
        opt.rect = image.rect();
        combo->style()->drawPrimitive(QStyle::PE_IndicatorToolBarSeparator, &opt, &p, combo);
        p.end();
        const int y = 4;
        QVERIFY(image.pixelColor(20, y) != QColor(Qt::white));
        QVERIFY(image.pixelColor(180, y) != QColor(Qt::white));
    }

    void wrapCheckBoxFirstLine()
    {
        // SPEC 6a 12차(카드형 체크박스 → 칸 열): 줄 바꿈 체크박스는 폭 상한이 없고, 어절(공백) 단위로 줄을 바꾸며, 상자는 첫 줄에 선다.
        fs::ThemeManager::instance().setDesign(fs::Design::PaperFluent);
        const QString text = u"프로세스·서비스 보기를 열 때 관리자 도우미 자동 시작"_s;
        const QString head = u"프로세스·서비스 보기를 열 때 관리자"_s;
        // 폭 상한 없음 — 한 줄 폭은 QCheckBox 와 같고(280 을 넘어도) 그 폭에서는 한 줄, 넓은 칸에서도 한 줄 폭까지만
        QCheckBox plain(text + u' ' + text);
        fm::ui::WrapCheckBox wide(text + u' ' + text);
        fm::ui::WrapCheckBox one(u"짧은 문구"_s);
        QCOMPARE(wide.sizeHint().width(), plain.sizeHint().width());
        QVERIFY(wide.sizeHint().width() > 280);
        QCOMPARE(wide.sizeHint().height(), one.sizeHint().height());
        QCOMPARE(wide.sizePolicy().horizontalPolicy(), QSizePolicy::Maximum);
        QVERIFY(wide.hasHeightForWidth());
        // 어절 단위: 줄은 원문 낱말 그대로(음절 사이에서 끊지 않는다), 니모닉 &는 폭에 넣지 않는다
        fm::ui::WrapCheckBox wrap(text);
        const QFontMetricsF metrics(wrap.font());
        const qreal column = metrics.horizontalAdvance(head);
        bool overflow = true;
        const QStringList lines = fm::ui::WrapCheckBox::wrapWords(text, metrics, column, &overflow).split(u'\n');
        QVERIFY(!overflow);
        QCOMPARE(lines, (QStringList{head, u"도우미 자동 시작"_s}));
        QCOMPARE(fm::ui::WrapCheckBox::plainText(u"해시 검증(&V) && 확인"_s), u"해시 검증(V) & 확인"_s);
        QCOMPARE(fm::ui::WrapCheckBox::wrapWords(u"검증(&V) 확인"_s, metrics, metrics.horizontalAdvance(u"검증(V) 확인"_s)), u"검증(&V) 확인"_s);
        fm::ui::WrapCheckBox::wrapWords(u"가나다라마바사아자차카타파하"_s, metrics, 40, &overflow);
        QVERIFY2(overflow, "칸보다 긴 낱말만 글자 단위로 자른다");
        // 두 줄 높이 = 한 줄 높이 + 글자 한 줄(같은 글꼴의 두 줄 · 한 줄 경계 상자 차이)
        const int gap = wrap.style()->pixelMetric(QStyle::PM_IndicatorWidth, nullptr, &wrap)
                        + wrap.style()->pixelMetric(QStyle::PM_CheckBoxLabelSpacing, nullptr, &wrap);
        const int twoLines = gap + int(std::ceil(column));
        const QFontMetrics ints(wrap.font());
        const int extraLine = ints.boundingRect(QRect(0, 0, 1000, 1000), Qt::AlignLeft | Qt::AlignTop, u"가\n가"_s).height()
                              - ints.boundingRect(QRect(0, 0, 1000, 1000), Qt::AlignLeft | Qt::AlignTop, u"가"_s).height();
        QCOMPARE(wrap.heightForWidth(twoLines), one.sizeHint().height() + extraLine);
        QCOMPARE(wrap.heightForWidth(wrap.sizeHint().width()), one.sizeHint().height());
        // 상자는 첫 줄: 두 줄로 그린 상자 칸(x 0..15)은 한 줄 체크박스와 첫 줄 띠에서 같고, 그 아래는 바탕뿐
        QWidget window;
        window.resize(twoLines + 40, 200);
        auto *first = new fm::ui::WrapCheckBox(u"짧은 문구"_s, &window);
        auto *second = new fm::ui::WrapCheckBox(text, &window);
        for (auto *check : {first, second}) {
            check->setFocusPolicy(Qt::NoFocus);
            // 창 바탕은 위치마다 다를 수 있다(종이 결) — 두 체크박스를 같은 단색 바탕에 그린다
            QPalette flat = check->palette();
            flat.setColor(QPalette::Window, Qt::white);
            check->setPalette(flat);
            check->setAutoFillBackground(true);
        }
        first->setGeometry(20, 20, twoLines, first->sizeHint().height());
        second->setGeometry(20, 80, twoLines, second->heightForWidth(twoLines));
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTest::mouseMove(&window, QPoint(2, 2));  // 마우스가 어느 쪽에도 올라 있지 않게(hover 색이 다르다)
        QTest::qWait(20);
        const QImage a = shot(first), b = shot(second);
        const int band = first->height();
        const QColor ground = b.pixelColor(0, b.height() - 1);
        bool drawn = false;
        for (int y = 0; y < band; ++y)
            for (int x = 0; x < 16; ++x) {
                QCOMPARE(b.pixelColor(x, y), a.pixelColor(x, y));
                drawn = drawn || a.pixelColor(x, y) != ground;
            }
        QVERIFY2(drawn, "상자가 첫 줄 띠에 그려진다");
        for (int y = band; y < b.height(); ++y)
            for (int x = 0; x < 16; ++x)
                QCOMPARE(b.pixelColor(x, y), ground);
        // 카드 폼: 체크박스 줄은 빈 레이블 + 칸 열 — 상자 x = 입력 칸 x, 레이블 열 최소 160 + 간격 16, 여백 16, 높이는 heightForWidth
        QWidget card;
        auto *form = new QFormLayout(&card);
        fm::ui::setupCardForm(form);
        auto *field = new QLineEdit(&card);
        form->addRow(u"주기"_s, field);
        auto *check = fm::ui::addCheckRow(form, text);
        QCOMPARE(check->parentWidget(), &card);
        card.resize(16 + 160 + 16 + twoLines + 16, 200);
        card.show();
        QVERIFY(QTest::qWaitForWindowExposed(&card));
        QTRY_COMPARE(field->x(), 16 + 160 + 16);
        QCOMPARE(check->x(), field->x());
        QCOMPARE(check->width(), twoLines);
        QCOMPARE(check->height(), check->heightForWidth(twoLines));
        QVERIFY(check->height() > one.sizeHint().height());
        QCOMPARE(form->horizontalSpacing(), 16);
        QCOMPARE(form->verticalSpacing(), 8);
        // 나중에 붙은 레이블도 최소 폭을 받는다
        auto *later = new QLineEdit(&card);
        form->addRow(u"나중"_s, later);
        QTRY_COMPARE(later->x(), field->x());
        // 칸 열 도움말(줄 바꿈 QLabel): 줄 높이는 heightForWidth — 황금비 sizeHint 로 위아래가 비지 않는다
        auto *help = new QLabel(QString(u"칸 열에 붙는 도움말 문장입니다. "_s).repeated(3), &card);
        help->setWordWrap(true);
        fm::ui::addFieldRow(form, help);
        card.resize(900, 400);
        QTRY_COMPARE(help->x(), field->x());
        QTRY_COMPARE(help->height(), help->heightForWidth(help->width()));
        // 칸을 숨기면 그 줄은 간격도 남기지 않는다
        const int before = form->sizeHint().height();
        help->hide();
        QVERIFY(form->sizeHint().height() < before - help->heightForWidth(help->width()));
        help->show();
        QTRY_VERIFY(form->labelForField(help) && form->labelForField(help)->isVisible());
    }

    void cardColumnsAndFixedLabels()
    {
        // 시안 hc-50-settings-19: 카드 두 열은 폭이 같고(기준 폭이 넓은 카드가 있어도) 간격 16, 고정 레이블 열(160)의 긴 레이블은
        // 줄을 바꾸고 칸은 그 줄의 가운데에 선다. 열은 내용의 최소 폭 아래로 줄지 않는다.
        fs::ThemeManager::instance().setDesign(fs::Design::PaperFluent);
        fm::ui::CardColumns columns;
        auto *wide = new QGroupBox(u"갱신"_s);
        auto *wideForm = new QFormLayout(wide);
        fm::ui::setupFixedCardForm(wideForm);
        auto *longCombo = new QComboBox;
        longCombo->addItem(u"사이클 기반(작업 관리자·Process Explorer 방식) 아주 긴 항목"_s);
        wideForm->addRow(u"기본 갱신 주기"_s, longCombo);
        fm::ui::addCheckRow(wideForm, QString(u"한 줄로 두면 열의 몫보다 넓은 체크박스 문구 "_s).repeated(4));
        columns.addCard(0, wide);
        auto *narrow = new QGroupBox(u"동작"_s);
        auto *form = new QFormLayout(narrow);
        fm::ui::setupFixedCardForm(form);
        auto *spin = new QSpinBox;
        form->addRow(u"관리자 도우미가 요청 없이 기다리다 스스로 끝나는 시간"_s, spin);
        auto *graceful = new fm::ui::WrapCheckBox(QString(u"창이 있으면 먼저 닫기를 요청 "_s).repeated(3));
        auto *wait = new QSpinBox;
        auto *gracefulRow = new fm::ui::CheckWithTrailing(graceful, wait);
        fm::ui::addFieldRow(form, gracefulRow);
        columns.addCard(1, narrow);
        columns.resize(900, 500);
        columns.show();
        QVERIFY(QTest::qWaitForWindowExposed(&columns));
        QTRY_COMPARE(columns.column(0)->width(), columns.column(1)->width());
        // 고정 레이블 카드의 콤보는 긴 항목으로 열의 최소 폭을 밀어내지 않는다
        QCOMPARE(longCombo->sizeAdjustPolicy(), QComboBox::AdjustToMinimumContentsLengthWithIcon);
        QVERIFY(columns.column(0)->minimumSizeHint().width() < 450);
        QCOMPARE(columns.column(1)->x() - (columns.column(0)->x() + columns.column(0)->width()), 16);
        QCOMPARE(wide->y(), 0);
        QCOMPARE(narrow->y(), 0);
        auto *label = qobject_cast<QLabel *>(form->labelForField(spin));
        QVERIFY(label);
        QVERIFY(label->wordWrap());
        QCOMPARE(label->width(), 160);
        QVERIFY(label->height() > label->fontMetrics().height() * 3 / 2);
        QCOMPARE(spin->x(), label->x() + 160 + 16);  // 그룹 상자 틀 1 + 여백 16 뒤의 레이블 열
        QVERIFY2(qAbs((spin->y() + spin->height() / 2) - (label->y() + label->height() / 2)) <= 1,
                 qPrintable(QStringLiteral("spin %1+%2 label %3+%4").arg(spin->y()).arg(spin->height()).arg(label->y()).arg(label->height())));
        // 체크박스 + 오른쪽 끝 칸: 칸은 오른쪽 끝 · 세로 가운데, 체크박스는 남는 폭에서 줄을 바꾸고 줄 높이가 그만큼 자란다
        QCOMPARE(gracefulRow->x(), spin->x());
        QCOMPARE(wait->x() + wait->width(), gracefulRow->width());
        QVERIFY(graceful->height() > graceful->sizeHint().height());
        QCOMPARE(graceful->height(), graceful->heightForWidth(graceful->width()));
        QCOMPARE(gracefulRow->height(), gracefulRow->heightForWidth(gracefulRow->width()));
        QVERIFY(graceful->x() + graceful->width() + 8 <= wait->x());
        QVERIFY(qAbs((wait->y() + wait->height() / 2) - gracefulRow->height() / 2) <= 1);
        QCOMPARE(columns.minimumSizeHint().width(),
                 columns.column(0)->minimumSizeHint().width() + columns.column(1)->minimumSizeHint().width() + 16);
    }
};

QTEST_MAIN(TestStyle)
#include "tst_style.moc"

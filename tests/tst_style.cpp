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
#include <fmstyle/PaperFluentStyle.h>
#include <fmstyle/StyleProps.h>
#include <fmstyle/ThemeManager.h>
#include <fmwidgets/Button.h>
#include <fmwidgets/FindBox.h>
#include <fmwidgets/PanelTabStrip.h>
#include <fmwidgets/CommandLine.h>
#include <fmwidgets/FunctionKeyBar.h>
#include <QSignalSpy>

#include <QApplication>
#include <QComboBox>
#include <QGroupBox>
#include <QHeaderView>
#include <QImage>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QPushButton>
#include <QScopeGuard>
#include <QSpinBox>
#include <QStyleFactory>
#include <QStyleOption>
#include <QTabBar>
#include <QTableWidget>
#include <QTest>
#include <QToolButton>
#include <QVBoxLayout>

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
        QCOMPARE(Tabs.height(), 32);
        QCOMPARE(Command.height(), 36);
        QCOMPARE(Keys.height(), 38);
        QCOMPARE(Button->height(), 26);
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
        QVERIFY(Keys.height() > 38);
        QVERIFY(Button->height() > 26);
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
        // 시안3: 시안1 구조를 잇는 PaperFluentStyle · 보드의 밀도(단추 28 · 입력 28 · 탭 30 · 머리글 24 · 행 22)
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
        QCOMPARE(button->sizeHint().height(), 28);
        QCOMPARE(edit->sizeHint().height(), 28);
        QCOMPARE(tabs->sizeHint().height(), 30);
        QCOMPARE(table->horizontalHeader()->sizeHint().height(), 24);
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

    void paperQuietButton()
    {
        // 시안3 보통 단추(A′): 창 + 글자색 4 % 단색 · 테두리 --btn-line · 아래 1 px 그림자.
        // 마우스 올림 8 % + 테두리 --fg3, 누름은 입력칸 바탕에 그림자 없음.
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
            // 아래 1 px: 보통 · 마우스 올림은 그림자(창 바탕보다 어둡다), 누름은 창 바탕 그대로
            QVERIFY2(normal.pixelColor(40, 27).lightness() < tc[fs::Token::Win].lightness(), qPrintable(name));
            QVERIFY2(hover.pixelColor(40, 27).lightness() < tc[fs::Token::Win].lightness(), qPrintable(name));
            near(pressed.pixelColor(40, 27), tc[fs::Token::Win], "누름 아래");
        }
    }

    void paperTextToolButtonHeight()
    {
        // 시안3 글자 도구 단추는 누름 단추 · 입력칸과 같은 28 — 글꼴을 키워도 누름 단추와 같은 높이.
        // 아이콘만 있는 도구 단추는 32 그대로.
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
        QCOMPARE(edit->sizeHint().height(), 28);
        QCOMPARE(push->sizeHint().height(), 28);
        QCOMPARE(tool->sizeHint().height(), 28);
        QCOMPARE(iconOnly->sizeHint().height(), 32);
        QFont big = host.window.font();
        big.setPointSize(20);
        host.window.setFont(big);
        QTest::qWait(20);
        QVERIFY(push->sizeHint().height() > 28);
        QCOMPARE(tool->sizeHint().height(), push->sizeHint().height());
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
        // 시안3은 제목 띠 안쪽 14 px에서 끝난다
        QCOMPARE(check.right(), rtl->rect().right() - (design == int(fs::Design::PaperFluent) ? 14 : 0));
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
};

QTEST_MAIN(TestStyle)
#include "tst_style.moc"

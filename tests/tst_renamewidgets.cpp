// 다중 이름 변경 위젯 테스트 — MaskEdit(자동 완성 · 빠른 수정 · 토큰 넣기 · 구간), RenamePlanModel/View(필터 ·
// 개수 · key 찾기 · 조각 공급자 · 제외 · 편집 · 키), RangePicker(범위 · 비는 행), TokenPalette(값 · 찾기 · 넣기),
// OffsetSpinBox(±시:분 · ±일d), SegmentedControl(탭 정지 1개 · 화살표 고르기), 열 정렬 · 권장 너비, 작은 카드 띠 · 배지 ·
// 적용 순서 줄.

#include <fmwidgets/Card.h>
#include <fmwidgets/MaskEdit.h>
#include <fmwidgets/OffsetSpinBox.h>
#include <fmwidgets/RenamePlanView.h>
#include <fmwidgets/RenameSteps.h>
#include <fmwidgets/SegmentedControl.h>
#include <fmwidgets/TokenPalette.h>

#include <QAbstractButton>
#include <QApplication>
#include <QCheckBox>
#include <QDateTime>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSignalSpy>
#include <QTest>
#include <QTreeWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;
namespace ui = fm::ui;
using Row = ui::RenamePlanRow;

namespace {

QList<Row> sampleRows()
{
    QList<Row> rows;
    const auto add = [&](int key, const QString &name, Row::State state, bool warning = false) {
        Row row;
        row.key = key;
        row.original = name + u".txt"_s;
        row.proposed = u"x"_s + QString::number(key) + u".txt"_s;
        row.state = state;
        row.warning = warning;
        row.size = 100 * key;
        rows.append(row);
    };
    add(0, u"a"_s, Row::State::Changed);
    add(1, u"b"_s, Row::State::Error);
    add(2, u"c"_s, Row::State::Unchanged, true);
    add(3, u"d"_s, Row::State::Excluded);
    add(4, u"e"_s, Row::State::Skipped);
    return rows;
}

bool activate(QWidget &window)
{
    window.show();
    window.activateWindow();
    return QTest::qWaitForWindowActive(&window);
}

} // namespace

class RenameWidgetsTest : public QObject
{
    Q_OBJECT

private slots:
    void offsetText()
    {
        QCOMPARE(ui::OffsetSpinBox::formatOffset(0), u"0"_s);
        QCOMPARE(ui::OffsetSpinBox::formatOffset(90 * 60), u"+1:30"_s);
        QCOMPARE(ui::OffsetSpinBox::formatOffset(-30), u"-0:00:30"_s);
        QCOMPARE(ui::OffsetSpinBox::formatOffset(86400), u"+1d"_s);
        QCOMPARE(ui::OffsetSpinBox::parseOffset(u"+9:00"_s), std::optional<int>(32400));
        QCOMPARE(ui::OffsetSpinBox::parseOffset(u"-1d"_s), std::optional<int>(-86400));
        QCOMPARE(ui::OffsetSpinBox::parseOffset(u"5"_s), std::optional<int>(5 * 3600));
        QVERIFY(!ui::OffsetSpinBox::parseOffset(u"1:61"_s));
        QVERIFY(!ui::OffsetSpinBox::parseOffset(u"abc"_s));
        ui::OffsetSpinBox box;
        box.setValue(3600);
        QCOMPARE(box.text(), u"+1:00"_s);
    }

    void maskEditCompletion()
    {
        QWidget window;
        auto *edit = new ui::MaskEdit(&window);
        edit->setCompletions({{u"N"_s, u"이름"_s, u"이름"_s}, {u"date"_s, u"날짜"_s, u"날짜"_s}, {u"date:yyyyMMdd"_s, u"형식"_s, u"날짜"_s}});
        QVERIFY(activate(window));
        edit->setFocus();
        QTRY_VERIFY(edit->hasFocus());
        // '[' 뒤에서 열리고, 입력이 거르고, Enter는 대화상자의 기본 단추가 아니라 목록이 받는다.
        QTest::keyClicks(edit, u"x[da"_s);
        QTRY_VERIFY(edit->isCompletionVisible());
        QCOMPARE(edit->completionList()->currentItem()->data(Qt::UserRole).toString(), u"date"_s);
        QTest::keyClick(edit, Qt::Key_Down);
        QCOMPARE(edit->completionList()->currentItem()->data(Qt::UserRole).toString(), u"date:yyyyMMdd"_s);
        QTest::keyClick(edit, Qt::Key_Up);
        QTest::keyClick(edit, Qt::Key_Return);
        QCOMPARE(edit->text(), u"x[date]"_s);
        QVERIFY(!edit->isCompletionVisible());
        // "[["는 글자라 열지 않는다. Esc는 목록만 닫는다. Ctrl+Space는 언제든 연다.
        QTest::keyClicks(edit, u"[["_s);
        QVERIFY(!edit->isCompletionVisible());
        edit->clear();
        QTest::keyClicks(edit, u"["_s);
        QTRY_VERIFY(edit->isCompletionVisible());
        QTest::keyClick(edit, Qt::Key_Escape);
        QVERIFY(!edit->isCompletionVisible());
        QTest::keyClick(edit, Qt::Key_Space, Qt::ControlModifier);
        QTRY_VERIFY(edit->isCompletionVisible());
        QTest::keyClick(edit, Qt::Key_Tab);
        QCOMPARE(edit->text(), u"[N]"_s);
        // 후보가 없으면(정규식 찾기) 열지 않는다.
        edit->setCompletions({});
        QTest::keyClicks(edit, u"["_s);
        QVERIFY(!edit->isCompletionVisible());
    }

    void maskEditFixAndInsert()
    {
        ui::MaskEdit edit;
        edit.setText(u"[foo]"_s);
        edit.applyFix(0, 5, u"[[foo]]"_s);
        QCOMPARE(edit.text(), u"[[foo]]"_s);
        edit.undo();
        QCOMPARE(edit.text(), u"[foo]"_s);
        // 쓰다 만 '[' 토큰은 바꾸고, 그 밖에서는 커서 자리에 넣는다. raw는 괄호 없이.
        edit.setText(u"a[N"_s);
        edit.insertToken(u"E"_s, false);
        QCOMPARE(edit.text(), u"a[E]"_s);
        edit.setText(u"ab"_s);
        edit.setCursorPosition(1);
        edit.insertToken(u"[["_s, true);
        QCOMPARE(edit.text(), u"a[[b"_s);
        edit.setText(u"[ToUpper("_s);
        edit.insertToken(u"E"_s, false);
        QCOMPARE(edit.text(), u"[ToUpper([E]"_s);
        edit.replaceAll(u"[N]_[C]"_s);
        edit.setSpans({{0, 3, ui::RenameTone::Name}, {4, 3, ui::RenameTone::Counter}, {7, 5, ui::RenameTone::Error}});
        QCoreApplication::processEvents();
        QCOMPARE(edit.spans().size(), 3);
        edit.undo();
        QCOMPARE(edit.text(), u"[ToUpper([E]"_s);
        QVERIFY(ui::renameToneColor(ui::RenameTone::Error).isValid());
        QVERIFY(ui::renameToneColor(ui::RenameTone::Name) != ui::renameToneColor(ui::RenameTone::Counter));
    }

    void previewModelFilters()
    {
        ui::RenamePlanModel model;
        model.setRows(sampleRows());
        QCOMPARE(model.count(ui::RenamePlanModel::All), 5);
        QCOMPARE(model.count(ui::RenamePlanModel::Changed), 1);
        QCOMPARE(model.count(ui::RenamePlanModel::Errors), 2);
        QCOMPARE(model.count(ui::RenamePlanModel::Warnings), 1);
        QCOMPARE(model.count(ui::RenamePlanModel::Unchanged), 2);
        QCOMPARE(model.rowCount(), 5);
        model.setFilter(ui::RenamePlanModel::Errors);
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(model.rowOfKey(1), 0);
        QCOMPARE(model.rowOfKey(4), 1);
        QCOMPARE(model.rowOfKey(0), -1);
        model.setFilter(ui::RenamePlanModel::All);
        // 제외 · 건너뜀은 원래 이름을 흐리게, 나머지는 공급자의 조각으로 그린다.
        model.setPartsProvider([](int key) { return QList<ui::RenamePart>{{u"x"_s, ui::RenameTone::Name}, {QString::number(key), ui::RenameTone::Counter}}; });
        QCOMPARE(model.partsOf(*model.rowAt(0)).size(), 2);
        QCOMPARE(model.partsOf(*model.rowAt(3)).first().text, u"d.txt"_s);
        QCOMPARE(model.statusOf(*model.rowAt(2)), u"변경 없음"_s);
        model.setStatusProvider([](int key) { return u"상태 %1"_s.arg(key); });
        QCOMPARE(model.index(1, ui::RenamePlanModel::Status).data().toString(), u"상태 1"_s);
        QCOMPARE(model.index(3, ui::RenamePlanModel::Include).data(Qt::CheckStateRole).toInt(), int(Qt::Unchecked));
        QCOMPARE(model.index(3, ui::RenamePlanModel::Proposed).data().toString(), u"d.txt"_s);
        QVERIFY(!(model.flags(model.index(3, ui::RenamePlanModel::Proposed)) & Qt::ItemIsEditable));
        QSignalSpy edited(&model, &ui::RenamePlanModel::edited);
        QSignalSpy toggled(&model, &ui::RenamePlanModel::includeToggled);
        QVERIFY(model.setData(model.index(0, ui::RenamePlanModel::Proposed), QVariantList{u"new.txt"_s, 2}, Qt::EditRole));
        QCOMPARE(edited.size(), 1);
        QCOMPARE(edited.first().at(0).toInt(), 0);
        QCOMPARE(edited.first().at(2).toInt(), 2);
        QVERIFY(!model.setData(model.index(0, ui::RenamePlanModel::Proposed), QVariantList{u"x0.txt"_s, 0}, Qt::EditRole));
        QVERIFY(model.setData(model.index(2, ui::RenamePlanModel::Include), Qt::Unchecked, Qt::CheckStateRole));
        QCOMPARE(toggled.first().first().toInt(), 2);
        model.setPaired(true);
        QVERIFY(model.index(0, ui::RenamePlanModel::Original).data().toString().contains(u'\n'));
        model.setDateTitle(u"촬영 날짜"_s);
        QCOMPARE(model.headerData(ui::RenamePlanModel::Date, Qt::Horizontal, Qt::DisplayRole).toString(), u"촬영 날짜"_s);
    }

    void previewViewKeys()
    {
        QWidget window;
        auto *layout = new QVBoxLayout(&window);
        auto *view = new ui::RenamePlanView(&window);
        layout->addWidget(view);
        window.resize(900, 400);
        view->planModel()->setRows(sampleRows());
        QVERIFY(activate(window));
        view->setFocus();
        view->selectKey(2);
        QCOMPARE(view->currentKey(), 2);
        QSignalSpy toggled(view->planModel(), &ui::RenamePlanModel::includeToggled);
        QSignalSpy moved(view, &ui::RenamePlanView::moveRequested);
        QSignalSpy returned(view, &ui::RenamePlanView::returnRequested);
        QTest::keyClick(view, Qt::Key_Space);
        QCOMPARE(toggled.size(), 1);
        QCOMPARE(toggled.first().first().toInt(), 2);
        QTest::keyClick(view, Qt::Key_Down, Qt::AltModifier);
        QCOMPARE(moved.size(), 1);
        QCOMPARE(moved.first().at(1).toInt(), 1);
        QTest::keyClick(view, Qt::Key_Return);
        QCOMPARE(returned.size(), 1);
        // 넓으면 한 줄에 모든 열, 두 줄 모드는 새 이름 열을 숨기고 원래 이름 칸에 둘 다 쓴다.
        view->setMode(0);
        QVERIFY(!view->isColumnHidden(ui::RenamePlanModel::Proposed));
        QVERIFY(!view->isColumnHidden(ui::RenamePlanModel::Size));
        view->setMode(1);
        QVERIFY(view->isColumnHidden(ui::RenamePlanModel::Proposed));
        QVERIFY(view->planModel()->isPaired());
        // 좁은 자동 모드(권장 너비보다 40 px 좁게): 크기가 먼저 빠지고, 이름은 아직 한 줄이다.
        view->setMode(2);
        window.resize(view->preferredWidth() - 40 + window.width() - view->width(), 400);
        QTRY_VERIFY(view->isColumnHidden(ui::RenamePlanModel::Size));
        QVERIFY(!view->planModel()->isPaired());
    }

    void previewColumns()
    {
        using M = ui::RenamePlanModel;
        ui::RenamePlanView view;
        auto rows = sampleRows();
        for (auto &row : rows)
            row.date = QDateTime(QDate(2026, 12, 28), QTime(22, 58));
        view.planModel()->setRows(rows);
        const auto *model = view.planModel();
        // 순서 · 크기 · 날짜 · 상태는 머리글과 같이 가운데, 두 이름 열은 왼쪽(기본).
        for (const int column : {int(M::Order), int(M::Size), int(M::Date), int(M::Status)})
            QCOMPARE(model->index(0, column).data(Qt::TextAlignmentRole).toInt(), int(Qt::AlignCenter));
        QVERIFY(!model->index(0, M::Original).data(Qt::TextAlignmentRole).isValid());
        QVERIFY(!model->index(0, M::Proposed).data(Qt::TextAlignmentRole).isValid());
        for (int section = 0; section < model->columnCount(); ++section)
            QCOMPARE(model->headerData(section, Qt::Horizontal, Qt::TextAlignmentRole).toInt(), int(Qt::AlignCenter));
        // 권장 너비면 모든 열이 한 줄로 보이고, 날짜는 줄임 없이 들어간다.
        view.setMode(2);
        view.resize(view.preferredWidth(), 240);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        QTRY_VERIFY(!view.isColumnHidden(M::Size));
        QVERIFY(!view.isColumnHidden(M::Date));
        QVERIFY(!view.isColumnHidden(M::Proposed));
        const QString date = model->index(0, M::Date).data().toString();
        QVERIFY(view.columnWidth(M::Date) >= view.fontMetrics().horizontalAdvance(date) + 8);
        // 긴 이름 폭을 주면 그만큼 넓어진다.
        QVERIFY(view.preferredWidth(300) > view.preferredWidth());
        // 40 px 좁으면 크기 열이 먼저 비켜 준다.
        view.resize(view.preferredWidth() - 40, 240);
        QTRY_VERIFY(view.isColumnHidden(M::Size));
        QVERIFY(!view.isColumnHidden(M::Proposed));
    }

    void compactCard()
    {
        ui::Card card(u"찾기 · 바꾸기"_s);
        auto *badge = new ui::RenameBadge(ui::RenameBadge::Kind::Step, u"2"_s);
        card.setLeadingWidget(badge);
        card.setMeta(u"적용 2단계"_s);
        auto *layout = new QVBoxLayout(&card);
        layout->addWidget(new QLineEdit);
        QCOMPARE(card.headerHeight(), ui::Card::kHeaderHeight);
        card.setCompact(true);
        QCOMPARE(card.headerHeight(), ui::Card::kCompactHeaderHeight);
        card.resize(280, 90);
        card.show();
        QVERIFY(QTest::qWaitForWindowExposed(&card));
        QCOMPARE(card.contentsMargins().top(), ui::Card::kCompactHeaderHeight);
        QCOMPARE(badge->parentWidget(), &card);
        QCOMPARE(card.leadingWidget(), badge);
        // 배지는 띠 안 왼쪽, 세로 가운데.
        QVERIFY(badge->geometry().bottom() < ui::Card::kCompactHeaderHeight);
        QVERIFY(qAbs(badge->geometry().center().y() - ui::Card::kCompactHeaderHeight / 2) <= 1);
        QVERIFY(badge->x() <= 12);
        // 제목 뒤 위젯(토큰 칩)은 제목 글자 바로 뒤, 같은 세로 가운데.
        auto *chip = new ui::RenameBadge(u"[C]"_s, ui::RenameTone::Counter);
        card.setTitleWidget(chip);
        QCOMPARE(card.titleWidget(), chip);
        QVERIFY(chip->x() > badge->geometry().right());
        QVERIFY(qAbs(chip->geometry().center().y() - badge->geometry().center().y()) <= 1);
        QVERIFY(chip->geometry().right() < card.width() - 10);
        card.setCompact(false);
        QCOMPARE(card.contentsMargins().top(), ui::Card::kHeaderHeight);
    }

    void stepStrip()
    {
        ui::RenameStepStrip strip;
        strip.setLead(u"적용 순서"_s);
        strip.setSteps({{u"1"_s, u"마스크"_s}, {u"2"_s, u"찾기·바꾸기"_s}, {u"✎"_s, u"직접 입력"_s, true}});
        QCOMPARE(strip.text(), u"적용 순서: 1 마스크 › 2 찾기·바꾸기 › ✎ 직접 입력"_s);
        QCOMPARE(strip.accessibleName(), strip.text());
        QCOMPARE(strip.sizeHint().height(), 22);
        const int wide = strip.sizeHint().width();
        strip.setSteps({{u"1"_s, u"마스크"_s}});
        QVERIFY(strip.sizeHint().width() < wide);
        const ui::RenameBadge token(u"[C]"_s, ui::RenameTone::Counter);
        const ui::RenameBadge step(ui::RenameBadge::Kind::Step, u"2"_s);
        QCOMPARE(step.sizeHint(), QSize(17, 17));
        QVERIFY(token.sizeHint().width() > step.sizeHint().width());
        QCOMPARE(token.tone(), ui::RenameTone::Counter);
    }

    void rangePicker()
    {
        ui::RangePicker picker;
        picker.setFormatter([](int first, int last, int count, bool fromEnd) { return u"%1,%2,%3,%4"_s.arg(first).arg(last).arg(count).arg(fromEnd); });
        picker.setSample(u"a😀cdef"_s, {6, 2, 10});
        QCOMPARE(picker.sampleLength(), 6);
        QVERIFY(picker.token().isEmpty());
        QTest::keyClick(&picker, Qt::Key_Home);
        QTest::keyClick(&picker, Qt::Key_Right, Qt::ShiftModifier);
        QTest::keyClick(&picker, Qt::Key_Right, Qt::ShiftModifier);
        QCOMPARE(picker.token(), u"0,2,6,0"_s);
        QCOMPARE(picker.emptyRows(), 0);
        picker.setFromEnd(true);
        QCOMPARE(picker.token(), u"0,2,6,1"_s);
        QCOMPARE(picker.emptyRows(), 1);  // 길이 2인 행은 뒤에서 4번째 글자가 없다
        QSignalSpy insert(&picker, &ui::RangePicker::insertRequested);
        QTest::keyClick(&picker, Qt::Key_Return);
        QCOMPARE(insert.size(), 1);
    }

    void tokenPalette()
    {
        ui::TokenPalette palette;
        palette.setItems({{u"N"_s, u"[N]"_s, u"이름"_s, u"이름 · 폴더"_s}, {u"E"_s, u"[E]"_s, u"확장자"_s, u"이름 · 폴더"_s},
                          {u"[["_s, u"[["_s, u"글자 ["_s, u"괄호 글자"_s, true}});
        palette.setValueProvider([](const ui::TokenPalette::Item &item) { return item.raw ? QString() : item.body + u"!"_s; });
        palette.refreshValues();
        auto *tree = palette.tokenTree();
        QCOMPARE(tree->topLevelItemCount(), 2);
        QCOMPARE(tree->topLevelItem(0)->child(0)->text(1), u"N!"_s);
        QSignalSpy insert(&palette, &ui::TokenPalette::insertRequested);
        palette.filterEdit()->setText(u"확장"_s);
        QCOMPARE(tree->topLevelItemCount(), 1);
        QCOMPARE(tree->topLevelItem(0)->childCount(), 1);
        QTest::keyClick(palette.filterEdit(), Qt::Key_Return);
        QCOMPARE(insert.size(), 1);
        QCOMPARE(insert.last().at(0).toString(), u"E"_s);
        QCOMPARE(insert.last().at(2).toBool(), false);
        QTest::keyClick(tree, Qt::Key_Return, Qt::ControlModifier);
        QCOMPARE(insert.last().at(2).toBool(), true);
        palette.filterEdit()->clear();
        tree->setCurrentItem(tree->topLevelItem(1)->child(0));
        QTest::keyClick(tree, Qt::Key_Return);
        QCOMPARE(insert.last().at(0).toString(), u"[["_s);
        QCOMPARE(insert.last().at(1).toBool(), true);
        auto *range = palette.rangePicker();
        range->setFormatter([](int first, int last, int, bool) { return u"N%1-%2"_s.arg(first + 1).arg(last + 1); });
        range->setSample(u"abcd"_s, {4, 1});
        QVERIFY(!palette.insertButton()->isEnabled());
        QTest::keyClick(range, Qt::Key_Home);
        QTest::keyClick(range, Qt::Key_Right, Qt::ShiftModifier);
        QVERIFY(palette.insertButton()->isEnabled());
        palette.insertButton()->click();
        QCOMPARE(insert.last().at(0).toString(), u"N1-2"_s);
    }

    void segmentedSingleTabStop()
    {
        ui::SegmentedControl control({u"a"_s, u"b"_s, u"c"_s});
        QCOMPARE(control.segmentButtons().size(), 3);
        for (auto *b : control.segmentButtons())
            QCOMPARE(b->focusPolicy(), Qt::StrongFocus);  // 기본: 조각마다 Tab
        control.setSingleTabStop(true);
        control.setCurrentIndex(1);
        QCOMPARE(control.button(0)->focusPolicy(), Qt::ClickFocus);
        QCOMPARE(control.button(1)->focusPolicy(), Qt::StrongFocus);
        QTest::keyClick(control.button(1), Qt::Key_Right);
        QCOMPARE(control.currentIndex(), 2);
        QCOMPARE(control.button(2)->focusPolicy(), Qt::StrongFocus);
        QCOMPARE(control.button(1)->focusPolicy(), Qt::ClickFocus);
        QTest::keyClick(control.button(2), Qt::Key_Right);
        QCOMPARE(control.currentIndex(), 2);
        QTest::keyClick(control.button(2), Qt::Key_Up);
        QCOMPARE(control.currentIndex(), 1);
        control.setItems({u"x"_s, u"y"_s});  // 다시 만든 조각에도 적용
        QCOMPARE(control.button(0)->focusPolicy(), Qt::ClickFocus);
        QCOMPARE(control.button(1)->focusPolicy(), Qt::StrongFocus);
        control.setSingleTabStop(false);
        for (auto *b : control.segmentButtons())
            QCOMPARE(b->focusPolicy(), Qt::StrongFocus);
    }
};

QTEST_MAIN(RenameWidgetsTest)
#include "tst_renamewidgets.moc"

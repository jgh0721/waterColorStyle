qt_add_library(fmwidgets STATIC
    include/fmwidgets/EnvironmentInputs.h
    EnvironmentInputs.cpp
    include/fmwidgets/ContentStack.h
    ContentStack.cpp
    include/fmwidgets/ScrollPanel.h
    ScrollPanel.cpp
    include/fmwidgets/PathEntryDelegate.h
    PathEntryDelegate.cpp
    include/fmwidgets/HexBufferEditor.h
    HexBufferEditor.cpp
    include/fmwidgets/DataInterpreter.h
    DataInterpreter.cpp
    include/fmwidgets/ValueInputs.h
    ValueInputs.cpp
    include/fmwidgets/KeySequenceDelegate.h
    include/fmwidgets/RenameComparisonView.h
    include/fmwidgets/RenameParts.h
    RenameParts.cpp
    include/fmwidgets/InputIndicator.h
    InputIndicator.cpp
    include/fmwidgets/InputPopup.h
    InputPopup.cpp
    include/fmwidgets/MarkBar.h
    MarkBar.cpp
    include/fmwidgets/MaskEdit.h
    MaskEdit.cpp
    include/fmwidgets/RenamePlanView.h
    RenamePlanView.cpp
    include/fmwidgets/RenameSteps.h
    RenameSteps.cpp
    include/fmwidgets/TokenPalette.h
    TokenPalette.cpp
    include/fmwidgets/TokenField.h
    TokenField.cpp
    include/fmwidgets/OffsetSpinBox.h
    OffsetSpinBox.cpp
    include/fmwidgets/Banner.h
    include/fmwidgets/ErrorPanel.h
    ErrorPanel.cpp
    include/fmwidgets/BarListCard.h
    include/fmwidgets/ReorderList.h
    include/fmwidgets/WindowChrome.h
    include/fmwidgets/WindowFrame.h
    include/fmwidgets/BreadcrumbBar.h
    include/fmwidgets/WrapCheckBox.h
    include/fmwidgets/CardForm.h
    include/fmwidgets/WrapLayout.h
    include/fmwidgets/Button.h
    include/fmwidgets/Card.h
    include/fmwidgets/CommandLine.h
    include/fmwidgets/ContentDialog.h
    include/fmwidgets/DialogCards.h
    include/fmwidgets/DialogChrome.h
    include/fmwidgets/DialogFooter.h
    include/fmwidgets/DialogHeader.h
    include/fmwidgets/DialogWidgets.h
    include/fmwidgets/DriveButton.h
    include/fmwidgets/FindBox.h
    include/fmwidgets/FlexLayout.h
    include/fmwidgets/FlowLayout.h
    include/fmwidgets/FunctionKeyBar.h
    include/fmwidgets/Glyph.h
    include/fmwidgets/KeyChip.h
    include/fmwidgets/Label.h
    include/fmwidgets/LaneLadder.h
    include/fmwidgets/LayoutBoxes.h
    include/fmwidgets/Menu.h
    include/fmwidgets/PairedTimeline.h
    include/fmwidgets/PanelStatusBar.h
    include/fmwidgets/PanelTabStrip.h
    include/fmwidgets/CalloutFrame.h
    CalloutFrame.cpp
    include/fmwidgets/StarRating.h
    StarRating.cpp
    include/fmwidgets/ProgressBar.h
    include/fmwidgets/ProgressRing.h
    include/fmwidgets/SegmentedControl.h
    include/fmwidgets/SettingsWidgets.h
    include/fmwidgets/Switch.h
    include/fmwidgets/Tag.h
    include/fmwidgets/Toast.h
    include/fmwidgets/ToolTip.h
    include/fmwidgets/TransferGraph.h
    BarListCard.cpp
    ContentDialog.cpp
    Controls.cpp
    DialogCards.cpp
    DialogHeader.cpp
    DialogParts.cpp
    DialogWidgets.cpp
    FlexLayout.cpp
    FlowLayout.cpp
    Label.cpp
    LaneLadder.cpp
    LayoutBoxes.cpp
    MainBars.cpp
    Menu.cpp
    PairedTimeline.cpp
    PanelChrome.cpp
    ReorderList.cpp
    WindowChrome.cpp
    WindowFrame.cpp
    ProgressRing.cpp
    SegmentedControl.cpp
    SettingsWidgets.cpp
    Toast.cpp
    ToolTip.cpp
    TransferGraph.cpp
)

add_library(Fm::widgets ALIAS fmwidgets)

target_include_directories(fmwidgets
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# InputIndicator는 입력 칸의 캐럿 자리와 깜박임을 비공개 헤더에서 읽는다.
# 가져온 대상을 링크하면 정적 라이브러리를 쓰는 모든 디렉터리에서도 그 대상을 찾아야 하므로 헤더 경로만 가져온다.
set(QT_NO_PRIVATE_MODULE_WARNING ON)
find_package(Qt6 REQUIRED COMPONENTS CorePrivate GuiPrivate WidgetsPrivate)
foreach(_module IN ITEMS Core Gui Widgets)
    target_include_directories(fmwidgets SYSTEM PRIVATE
        $<TARGET_PROPERTY:Qt6::${_module}Private,INTERFACE_INCLUDE_DIRECTORIES>)
endforeach()
if(WIN32)
    target_link_libraries(fmwidgets PRIVATE imm32)
endif()

# 공개 헤더가 fmstyle 헤더(Glyphs.h 등)를 쓰므로 Fm::style을 공개로 링크한다.
target_link_libraries(fmwidgets
    PUBLIC
        Qt6::Widgets
        Fm::style
    PRIVATE
        # ErrorPanel 그림(시안 조각 SVG 본문)
        Qt6::Svg
)

fm_set_compile_options(fmwidgets)

# The static library is also linked into the Designer plugin (a shared library).
set_target_properties(fmwidgets PROPERTIES POSITION_INDEPENDENT_CODE ON)

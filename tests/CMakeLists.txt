# Qt Test — 규칙 엔진 · 배치 계산 · 모델. ctest --preset 대신 빌드 폴더에서 ctest 로 실행한다.
find_package(Qt6 REQUIRED COMPONENTS Test)

if(TARGET Fm::filelist)
    qt_add_executable(tst_recordpainting tst_recordpainting.cpp)
    target_link_libraries(tst_recordpainting PRIVATE Fm::filelist Qt6::Test)
    fm_set_compile_options(tst_recordpainting)
    add_test(NAME tst_recordpainting COMMAND tst_recordpainting)

    qt_add_executable(tst_filelist tst_filelist.cpp)
    target_link_libraries(tst_filelist PRIVATE Fm::filelist Qt6::Test)
    # 비공개 그리기 규칙(ListPainting_p.h)도 검사한다.
    target_include_directories(tst_filelist PRIVATE ${PROJECT_SOURCE_DIR}/src/fmfilelist)
    fm_set_compile_options(tst_filelist)
    add_test(NAME tst_filelist COMMAND tst_filelist)
    # 화면 없이 실행하고, 개발용 Qt 키트의 DLL을 찾게 한다.
    # offscreen 플러그인은 Qt 글꼴 폴더만 읽으므로 Windows 글꼴 폴더를 알려 준다(이름 폭 측정 · 자동 2줄 판정).
    get_target_property(_qmake Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(_qtbin "${_qmake}" DIRECTORY)
    set(_testEnv "QT_QPA_PLATFORM=offscreen" "PATH=${_qtbin}\;$ENV{PATH}")
    if(WIN32)
        list(APPEND _testEnv "QT_QPA_FONTDIR=$ENV{WINDIR}/Fonts")
    endif()
    set_tests_properties(tst_filelist tst_recordpainting PROPERTIES ENVIRONMENT "${_testEnv}")

    # 메인 창 — 데모 앱의 창 · 패널 소스를 그대로 넣어 검사한다.
    set(_demo ${PROJECT_SOURCE_DIR}/app/fmdemo)
    qt_add_executable(tst_mainwindow tst_mainwindow.cpp
        ${_demo}/DockPanes.cpp ${_demo}/DockPanes.h
        ${_demo}/FilePanel.cpp ${_demo}/FilePanel.h ${_demo}/MainWindow.cpp ${_demo}/MainWindow.h
        ${_demo}/CatalogWindow.cpp ${_demo}/CatalogWindow.h ${_demo}/ThumbnailCompare.cpp ${_demo}/ThumbnailCompare.h
        ${_demo}/Snapshots.cpp ${_demo}/Snapshots.h ${_demo}/SingleInstance.cpp ${_demo}/SingleInstance.h)
    target_include_directories(tst_mainwindow PRIVATE ${_demo})
    find_package(Qt6 REQUIRED COMPONENTS Network)
    target_link_libraries(tst_mainwindow PRIVATE Fm::dialogs Fm::dock Fm::filelist Fm::widgets Qt6::Network Qt6::Test)
    if(WIN32)
        target_link_libraries(tst_mainwindow PRIVATE psapi)
    endif()
    fm_set_compile_options(tst_mainwindow)
    add_test(NAME tst_mainwindow COMMAND tst_mainwindow)
    set_tests_properties(tst_mainwindow PROPERTIES ENVIRONMENT "${_testEnv}")
endif()

if(TARGET Fm::dialogs)
    # 파일 작업 대화상자 — 이름 변경 엔진 · 계획기 · 진행 시뮬레이터 · 변형 전체 생성
    qt_add_executable(tst_dialogs tst_dialogs.cpp)
    target_link_libraries(tst_dialogs PRIVATE Fm::dialogs Qt6::Test)
    fm_set_compile_options(tst_dialogs)
    add_test(NAME tst_dialogs COMMAND tst_dialogs)
    set_tests_properties(tst_dialogs PROPERTIES ENVIRONMENT "${_testEnv}")
endif()

if(TARGET Fm::settings)
    # 설정 모델 — 테마 파생 규칙 · 색 구성표 · AppSettings JSON · 파일 그룹 매처 · 명령 키
    qt_add_executable(tst_settings tst_settings.cpp)
    target_link_libraries(tst_settings PRIVATE Fm::settings Qt6::Test)
    fm_set_compile_options(tst_settings)
    add_test(NAME tst_settings COMMAND tst_settings)
    set_tests_properties(tst_settings PROPERTIES ENVIRONMENT "${_testEnv}")
endif()

if(TARGET fmdesignerplugin)
    # Designer 플러그인 — 적재 · 등록 정보 · 위젯 생성 · 모든 .ui를 QUiLoader로 열기
    find_package(Qt6 REQUIRED COMPONENTS UiTools UiPlugin)
    qt_add_executable(tst_designer tst_designer.cpp)
    target_link_libraries(tst_designer PRIVATE Qt6::Widgets Qt6::UiTools Qt6::UiPlugin Qt6::Test)
    target_compile_definitions(tst_designer PRIVATE
        FM_DESIGNER_PLUGIN_PATH="$<TARGET_FILE:fmdesignerplugin>"
        FM_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_dependencies(tst_designer fmdesignerplugin)
    # 실제 Designer 코어(QDesignerComponents)로 승격 대상 등록을 확인한다 — 비공개 모듈이 없으면 그 항목만 건너뛴다
    set(QT_NO_PRIVATE_MODULE_WARNING ON)
    find_package(Qt6 QUIET COMPONENTS Designer DesignerComponentsPrivate)
    if(TARGET Qt6::DesignerComponentsPrivate)
        target_link_libraries(tst_designer PRIVATE Qt6::Designer Qt6::DesignerComponentsPrivate)
        target_compile_definitions(tst_designer PRIVATE FM_TEST_DESIGNER_CORE=1)
    else()
        target_compile_definitions(tst_designer PRIVATE FM_TEST_DESIGNER_CORE=0)
    endif()
    fm_set_compile_options(tst_designer)
    add_test(NAME tst_designer COMMAND tst_designer)
    set_tests_properties(tst_designer PROPERTIES ENVIRONMENT "${_testEnv}")
endif()

# 진행 고리 · 떠 있는 위젯 — ProgressRing · ToolTip · Menu · MenuBar · ContentDialog(두 디자인)
qt_add_executable(tst_popups tst_popups.cpp)
target_link_libraries(tst_popups PRIVATE Fm::widgets Qt6::Test)
fm_set_compile_options(tst_popups)
add_test(NAME tst_popups COMMAND tst_popups)
set_tests_properties(tst_popups PROPERTIES ENVIRONMENT "${_testEnv}")

# 다중 이름 변경 위젯 — MaskEdit · RenamePlanView · TokenPalette · RangePicker · OffsetSpinBox · SegmentedControl 탭 정지
qt_add_executable(tst_renamewidgets tst_renamewidgets.cpp)
target_link_libraries(tst_renamewidgets PRIVATE Fm::widgets Qt6::Test)
fm_set_compile_options(tst_renamewidgets)
add_test(NAME tst_renamewidgets COMMAND tst_renamewidgets)
set_tests_properties(tst_renamewidgets PROPERTIES ENVIRONMENT "${_testEnv}")

# 웹 배치 — 흐름 배치(FlowLayout) · 유연 상자(FlexLayout)
qt_add_executable(tst_layouts tst_layouts.cpp)
target_link_libraries(tst_layouts PRIVATE Fm::widgets Qt6::Test)
fm_set_compile_options(tst_layouts)
add_test(NAME tst_layouts COMMAND tst_layouts)
set_tests_properties(tst_layouts PROPERTIES ENVIRONMENT "${_testEnv}")

# Qt 표준 위젯 스타일(두 디자인) — 틀 없는 입력 · 읽기 전용 · 납작한 단추 · 도구 단추 메뉴 · 그룹 상자 제목 · 콤보 구분선
# · 시안3 보통 단추 · 글자 도구 단추 높이 · 패널 탭 줄(새 탭 단추 위치 · 채운 비활성 탭 · 위치 종류 아이콘)
qt_add_executable(tst_style tst_style.cpp)
target_link_libraries(tst_style PRIVATE Fm::style Fm::widgets Qt6::Test)
fm_set_compile_options(tst_style)
add_test(NAME tst_style COMMAND tst_style)
set_tests_properties(tst_style PROPERTIES ENVIRONMENT "${_testEnv}")

# 도크 — QDockWidget 스타일 치수(세 디자인)와 fmdock 2(배치 · 끌어 놓기 판정 · 떠 있는 창 · 자동 숨김 · 상태 · 포커스).
# 내부 판정(DropResolver) · 상태 코덱(StateCodec)도 직접 검사한다.
qt_add_executable(tst_dock tst_dock.cpp)
target_link_libraries(tst_dock PRIVATE Fm::dock Fm::style Qt6::Test)
target_include_directories(tst_dock PRIVATE ${PROJECT_SOURCE_DIR}/src/fmdock)
fm_set_compile_options(tst_dock)
add_test(NAME tst_dock COMMAND tst_dock)
set_tests_properties(tst_dock PROPERTIES ENVIRONMENT "${_testEnv}")

# 도크 성능(07 §8) — 도크 50개 등록 · 첫 표시, 상태 저장 · 복원, 디자인 전환. 수치를 출력하고 목표를 넘으면 실패한다.
qt_add_executable(tst_dock_bench tst_dock_bench.cpp)
target_link_libraries(tst_dock_bench PRIVATE Fm::dock Fm::style Qt6::Test)
target_include_directories(tst_dock_bench PRIVATE ${PROJECT_SOURCE_DIR}/src/fmdock)
if(WIN32)
    target_link_libraries(tst_dock_bench PRIVATE psapi)
endif()
fm_set_compile_options(tst_dock_bench)
add_test(NAME tst_dock_bench COMMAND tst_dock_bench)
set_tests_properties(tst_dock_bench PROPERTIES ENVIRONMENT "${_testEnv}" LABELS "bench")

# Registry editor reusable input widgets and opt-in navigation behavior.
qt_add_executable(tst_registrywidgets tst_registrywidgets.cpp)
target_link_libraries(tst_registrywidgets PRIVATE Fm::widgets Qt6::Test)
fm_set_compile_options(tst_registrywidgets)
add_test(NAME tst_registrywidgets COMMAND tst_registrywidgets)
set_tests_properties(tst_registrywidgets PROPERTIES ENVIRONMENT "${_testEnv}")

# 색 표시 목록 막대 — 칩 클릭 · × · Delete · 모두 지우기 · Tab 이동 · 좁은 너비의 +N 메뉴 · 번호 색 견본
qt_add_executable(tst_markbar tst_markbar.cpp)
target_link_libraries(tst_markbar PRIVATE Fm::widgets Qt6::Test)
fm_set_compile_options(tst_markbar)
add_test(NAME tst_markbar COMMAND tst_markbar)
set_tests_properties(tst_markbar PROPERTIES ENVIRONMENT "${_testEnv}")

# 입력 표시 — 색 캐럿 픽셀 · 깜박임 · 대상 칸 · 조합 모양 · 배지 자리
set(QT_NO_PRIVATE_MODULE_WARNING ON)
find_package(Qt6 REQUIRED COMPONENTS CorePrivate GuiPrivate WidgetsPrivate)
qt_add_executable(tst_inputindicator tst_inputindicator.cpp)
target_link_libraries(tst_inputindicator PRIVATE Fm::widgets Qt6::Test Qt6::WidgetsPrivate)
fm_set_compile_options(tst_inputindicator)
add_test(NAME tst_inputindicator COMMAND tst_inputindicator)
set_tests_properties(tst_inputindicator PROPERTIES ENVIRONMENT "${_testEnv}")

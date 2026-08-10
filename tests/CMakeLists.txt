# Test executable is deliberately independent of the `project` target's own
# source list -- it links directly against the specific core/style/widget
# .cpp files each test file needs, not main.cpp or anything network-related
# (Server, SessionRegistry, ...), since none of what's tested here touches
# the network layer at all. Keeping this separate avoids any risk of a test
# harness change affecting how the real server binary builds.
find_package(Catch2 CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)


add_executable(lumina_tests
    VNodeTests.cpp
    DiffTests.cpp
    StateTests.cpp
    ColorTests.cpp
    StyleTests.cpp
    AttributesTests.cpp
    WidgetSmokeTests.cpp
    BuilderTests.cpp
    EventBindingTests.cpp
    LiveChartTests.cpp
    LogPanelTests.cpp
    NotificationCenterTests.cpp
    TreeTests.cpp
    StepperTests.cpp
    TimelineTests.cpp
    GlowButtonTests.cpp
    GaugeTests.cpp
    RatingTests.cpp
    BreadcrumbTests.cpp
    CalendarTests.cpp
    KnobTests.cpp
    AutocompleteTests.cpp
    FileUploadTests.cpp
    SplitterTests.cpp
    ${CMAKE_SOURCE_DIR}/src/core/VNode.cpp
    ${CMAKE_SOURCE_DIR}/src/core/Diff.cpp
    ${CMAKE_SOURCE_DIR}/src/core/EventRouter.cpp
    ${CMAKE_SOURCE_DIR}/src/style/Attributes.cpp
    ${CMAKE_SOURCE_DIR}/src/style/Style.cpp
    ${CMAKE_SOURCE_DIR}/src/style/Presets.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Picker.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Label.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/TextInput.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Chart.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/LiveChart.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/ListView.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/LogPanel.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/NotificationCenter.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Tree.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Stepper.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Timeline.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/GlowButton.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Gauge.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Rating.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Breadcrumb.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Calendar.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Knob.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Autocomplete.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/FileUpload.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Splitter.cpp
    ${CMAKE_SOURCE_DIR}/src/layouts/Row.cpp
    ${CMAKE_SOURCE_DIR}/src/layouts/Column.cpp
    ${CMAKE_SOURCE_DIR}/src/layouts/Card.cpp
)

target_include_directories(lumina_tests PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(lumina_tests PRIVATE
    Catch2::Catch2WithMain
    nlohmann_json::nlohmann_json
)

list(APPEND CMAKE_MODULE_PATH ${Catch2_DIR})
include(CTest)
include(Catch)
catch_discover_tests(lumina_tests)

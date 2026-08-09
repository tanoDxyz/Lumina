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

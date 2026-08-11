cmake_minimum_required(VERSION 4.3)
project(project)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Requires uwebsockets[ssl] (pulls in OpenSSL) for the active triplet. Set to
# OFF if you reinstall uwebsockets without the ssl feature and need this to
# keep compiling -- the app degrades to plain HTTP at runtime either way.
option(LUMINA_ENABLE_SSL "Build with TLS support (requires the uwebsockets[ssl] vcpkg feature)" ON)

# True when this CMakeLists.txt is the top of the build (built directly),
# false when another project pulled Lumina in via FetchContent/
# add_subdirectory. Examples, tests, and the `project` demo binary only make
# sense in the former case -- a consuming project linking against
# lumina::lumina shouldn't also build all 52 examples and the Catch2 suite.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(LUMINA_IS_TOP_LEVEL ON)
else()
    set(LUMINA_IS_TOP_LEVEL OFF)
endif()

find_package(asio CONFIG REQUIRED)
find_package(unofficial-uwebsockets CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(Threads REQUIRED)

# The framework itself, as one library a consuming project links against via
# lumina::lumina -- every core/net/config/util/style/layouts/widgets source.
# Server.hpp and the widget/layout headers whose logic is templates or
# inline need no .cpp here; only what actually compiles to object code does.
add_library(lumina STATIC
    src/config/ServerConfig.cpp
    src/config/ConfigLoader.cpp
    src/util/Logger.cpp
    src/util/Network.cpp
    src/net/TickBroadcaster.cpp
    src/net/IpFilter.cpp
    src/core/VNode.cpp
    src/core/EventRouter.cpp
    src/core/Diff.cpp
    src/style/Attributes.cpp
    src/style/Style.cpp
    src/style/Presets.cpp
    src/layouts/Row.cpp
    src/layouts/Column.cpp
    src/layouts/Card.cpp
    src/layouts/Responsive.cpp
    src/widgets/Alert.cpp
    src/widgets/Autocomplete.cpp
    src/widgets/Avatar.cpp
    src/widgets/Badge.cpp
    src/widgets/Breadcrumb.cpp
    src/widgets/Button.cpp
    src/widgets/Calendar.cpp
    src/widgets/Chart.cpp
    src/widgets/Checkbox.cpp
    src/widgets/Chip.cpp
    src/widgets/ColorPicker.cpp
    src/widgets/Combobox.cpp
    src/widgets/DatePicker.cpp
    src/widgets/Dialog.cpp
    src/widgets/Divider.cpp
    src/widgets/Expansion.cpp
    src/widgets/FileUpload.cpp
    src/widgets/Gauge.cpp
    src/widgets/GlowButton.cpp
    src/widgets/Image.cpp
    src/widgets/Knob.cpp
    src/widgets/Label.cpp
    src/widgets/Link.cpp
    src/widgets/ListView.cpp
    src/widgets/LiveChart.cpp
    src/widgets/LogPanel.cpp
    src/widgets/Menu.cpp
    src/widgets/NotificationCenter.cpp
    src/widgets/NumberInput.cpp
    src/widgets/Picker.cpp
    src/widgets/ProgressBar.cpp
    src/widgets/RadioGroup.cpp
    src/widgets/Rating.cpp
    src/widgets/Slider.cpp
    src/widgets/SortableList.cpp
    src/widgets/Spinner.cpp
    src/widgets/Splitter.cpp
    src/widgets/Stepper.cpp
    src/widgets/Switch.cpp
    src/widgets/Table.cpp
    src/widgets/Tabs.cpp
    src/widgets/TagInput.cpp
    src/widgets/TextArea.cpp
    src/widgets/TextInput.cpp
    src/widgets/TimePicker.cpp
    src/widgets/Timeline.cpp
    src/widgets/Tooltip.cpp
    src/widgets/Tree.cpp
)
add_library(lumina::lumina ALIAS lumina)

# PUBLIC: both this library's own .cpp files and every consumer's #include
# resolve headers the same way, e.g. "lumina/net/Server.hpp". BUILD_INTERFACE
# handles the FetchContent/add_subdirectory case (source tree still exists);
# INSTALL_INTERFACE is the `cmake --install` case (source tree may not).
target_include_directories(lumina PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# PUBLIC: Server.hpp (a header every consumer includes directly) uses these
# too, so they need to reach the consumer's own translation units, not just
# this library's.
target_link_libraries(lumina PUBLIC
    asio::asio
    unofficial::uwebsockets::uwebsockets
    nlohmann_json::nlohmann_json
    Threads::Threads
)

if(LUMINA_ENABLE_SSL)
    # PUBLIC: Server.hpp/main.cpp-style consumers gate Server<true> behind
    # this same macro, so it has to be visible wherever lumina::lumina is
    # linked, not just inside this library's own .cpp files.
    target_compile_definitions(lumina PUBLIC LUMINA_SSL_ENABLED)
endif()

if(LUMINA_IS_TOP_LEVEL)
    # main.cpp is just the framework's own run flow -- load config,
    # construct a Server, run it -- demonstrating lumina::lumina as a
    # consumer would use it.
    add_executable(project main.cpp)
    target_link_libraries(project PRIVATE lumina::lumina)

    # CLion/CMake build out-of-tree (cmake-build-debug, etc.), so config/
    # and www/ have to be copied next to the binary for the default
    # relative paths ("config/lumina.config.json", staticRoot "www") to
    # resolve at run time.
    add_custom_command(TARGET project POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/www $<TARGET_FILE_DIR:project>/www
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/config $<TARGET_FILE_DIR:project>/config
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/certs $<TARGET_FILE_DIR:project>/certs
    )

    add_subdirectory(examples)

    enable_testing()
    add_subdirectory(tests)
endif()
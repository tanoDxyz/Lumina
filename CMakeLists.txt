cmake_minimum_required(VERSION 4.3)
project(project)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Requires uwebsockets[ssl] (pulls in OpenSSL) for the active triplet. Set to
# OFF if you reinstall uwebsockets without the ssl feature and need this to
# keep compiling -- the app degrades to plain HTTP at runtime either way.
option(LUMINA_ENABLE_SSL "Build with TLS support (requires the uwebsockets[ssl] vcpkg feature)" ON)

find_package(asio CONFIG REQUIRED)
find_package(unofficial-uwebsockets CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(Threads REQUIRED)

# main.cpp is just the framework's own run flow -- load config, construct a
# Server, run it -- so this target only needs what Server.hpp itself pulls
# in (config, core, net, util); no widgets/layouts/style sources, since
# main.cpp never references any of them. Those all still build, just as
# part of examples/ instead, each example listing exactly the sources that
# specific demo needs -- see examples/CMakeLists.txt.
add_executable(project
    main.cpp
    src/config/ServerConfig.cpp
    src/config/ConfigLoader.cpp
    src/util/Logger.cpp
    src/util/Network.cpp
    include/lumina/util/Network.h
    src/net/TickBroadcaster.cpp
    src/net/IpFilter.cpp
    src/core/VNode.cpp
    include/lumina/core/VNode.h
    include/lumina/core/State.h
    include/lumina/core/Builder.h
    include/lumina/core/EventBinding.h
    src/core/EventRouter.cpp
    include/lumina/core/EventRouter.h
    src/core/Diff.cpp
    include/lumina/core/Diff.h
)

target_include_directories(project PRIVATE include)

target_link_libraries(project PRIVATE
    asio::asio
    unofficial::uwebsockets::uwebsockets
    nlohmann_json::nlohmann_json
    Threads::Threads
)

if(LUMINA_ENABLE_SSL)
    target_compile_definitions(project PRIVATE LUMINA_SSL_ENABLED)
endif()

# CLion/CMake build out-of-tree (cmake-build-debug, etc.), so config/ and
# www/ have to be copied next to the binary for the default relative paths
# ("config/lumina.config.json", staticRoot "www") to resolve at run time.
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
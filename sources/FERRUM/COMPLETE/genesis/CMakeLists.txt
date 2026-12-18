cmake_minimum_required(VERSION 3.21)
project(Genesis LANGUAGES CXX C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../CORE/cmake/armistice_source_config.cmake")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

option(GENESIS_STATIC "Build with static Qt6" OFF)

if(GENESIS_STATIC)
    armistice_select_qt(TRUE)
    set(QT_SKIP_AUTO_PLUGIN_INCLUSION TRUE)
else()
    armistice_select_qt(FALSE)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
armistice_capture_qt_prefix()

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../CORE ${CMAKE_BINARY_DIR}/armistice_core)

set(GENESIS_SOURCES
    src/main.cpp
    src/genesis_studio.cpp
    src/genesis_engine.cpp
    src/genesis_canvas.cpp
)

include(${CMAKE_CURRENT_SOURCE_DIR}/../../CORE/cmake/armistice_app_icon.cmake)
armistice_app_icon(genesis GENESIS_RC)
add_executable(genesis WIN32 ${GENESIS_SOURCES} ${GENESIS_RC})

target_include_directories(genesis PRIVATE
    src
    ${CMAKE_CURRENT_SOURCE_DIR}/../../CORE/include
)

if(GENESIS_STATIC)
    target_compile_definitions(genesis PRIVATE QT_STATICPLUGIN)
    target_link_libraries(genesis PRIVATE armistice_core dwmapi)
    set_property(TARGET genesis PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded")
    set_property(TARGET armistice_core PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded")
    set_property(TARGET armistice_engine PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded")

    set(QTS "${ARMISTICE_QT_ROOT}")
    target_link_options(genesis PRIVATE
        /WHOLEARCHIVE:${QTS}/plugins/platforms/qwindows.lib
        /WHOLEARCHIVE:${QTS}/plugins/styles/qmodernwindowsstyle.lib
        /WHOLEARCHIVE:${QTS}/plugins/imageformats/qico.lib
    )
    target_link_libraries(genesis PRIVATE
        ${QTS}/plugins/platforms/qwindows.lib
        ${QTS}/plugins/styles/qmodernwindowsstyle.lib
        ${QTS}/plugins/imageformats/qico.lib
        ${QTS}/lib/Qt6BundledFreetype.lib
        ${QTS}/lib/Qt6BundledHarfbuzz.lib
        ${QTS}/lib/Qt6BundledLibpng.lib
        ${QTS}/lib/Qt6BundledZLIB.lib
        ${QTS}/lib/Qt6BundledPcre2.lib
        winspool uxtheme imm32 winmm d3d11 dxgi dxguid dwrite opengl32 mscms
        uiautomationcore shcore shlwapi setupapi d3d9 wtsapi32
    )
else()
    target_link_libraries(genesis PRIVATE armistice_core dwmapi)
endif()

target_compile_definitions(genesis PRIVATE NOMINMAX)
target_compile_options(genesis PRIVATE
    /Zc:__cplusplus /permissive- /W3 /utf-8 /O2 /fp:fast
)
# NOTE: OpenMP intentionally disabled. /openmp:llvm links libomp140.x86_64.dll
# which breaks onefile distribution on naked Windows. Parallel loops use
# armistice::parallel_for (std::thread-based, see armistice/armistice_parallel.h).

include(CTest)
include(${CMAKE_CURRENT_SOURCE_DIR}/../../CORE/cmake/armistice_product_test.cmake)
if(BUILD_TESTING)
    armistice_add_product_test(genesis genesis_contract_test
        tests/genesis_contract_test.cpp src/genesis_engine.cpp)
endif()

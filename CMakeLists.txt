cmake_minimum_required(VERSION 3.20)
project(TabType VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(DEFINED QT_PATH)
    file(TO_CMAKE_PATH "${QT_PATH}" QT_PATH_NORM)
    list(APPEND CMAKE_PREFIX_PATH ${QT_PATH_NORM})
    message(STATUS "Using QT_PATH: ${QT_PATH_NORM}")
endif()

# 开启 Qt 自动处理
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 查找 Qt6 组件
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

# ==========================================
# 手动列举源文件和头文件 (最佳实践)
# ==========================================
set(HEADERS
    include/core/ConfigManager.hpp
    include/core/ClipboardInserter.hpp
    include/core/HotkeyManager.hpp
    include/ui/SettingsWindow.hpp
    include/ui/PopupMenu.hpp
    include/ui/TrayManager.hpp
    include/ui/HotkeyLineEdit.hpp
)

set(SOURCES
    src/main.cpp
    src/core/ConfigManager.cpp
    src/core/ClipboardInserter.cpp
    src/core/HotkeyManager.cpp
    src/ui/SettingsWindow.cpp
    src/ui/PopupMenu.cpp
    src/ui/TrayManager.cpp
    src/ui/HotkeyLineEdit.cpp
)

set(RESOURCES
    resources/app.rc
    resources/resources.qrc
)

# 创建可执行文件 (WIN32 表示 Windows 下不弹出控制台黑框)
add_executable(${PROJECT_NAME} WIN32
    ${SOURCES}
    ${HEADERS}
    ${RESOURCES}
)

# ==========================================
# 核心修改：设置输出目录为与 build 同级的 dist 目录
# ==========================================
set(DIST_DIR "${CMAKE_SOURCE_DIR}/dist")

set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${DIST_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${DIST_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${DIST_DIR}"
)

# 设置包含目录
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# 链接 Qt 库和 Windows API 库
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    user32      # 键盘钩子, 剪贴板, 模拟输入
    shell32     # 系统托盘, Shell 相关
)

# 编译选项
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /utf-8 /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -pedantic)
endif()

# ==========================================
# 开发辅助：自动执行 windeployqt (Release 模式下)
# ==========================================
if(WIN32 AND CMAKE_BUILD_TYPE STREQUAL "Release")
    get_target_property(_qmake_executable Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(_qt_bin_dir "${_qmake_executable}" DIRECTORY)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${_qt_bin_dir}")

    if(WINDEPLOYQT_EXECUTABLE)
        # 此时 $<TARGET_FILE:${PROJECT_NAME}> 路径已经指向了 dist 目录
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND "${WINDEPLOYQT_EXECUTABLE}" --no-translations --no-system-d3d-compiler --no-opengl-sw "$<TARGET_FILE:${PROJECT_NAME}>"
            COMMENT "Running windeployqt on ${PROJECT_NAME} in dist directory..."
        )
    endif()
endif()

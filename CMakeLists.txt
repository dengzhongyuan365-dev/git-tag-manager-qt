cmake_minimum_required(VERSION 3.10)
project(git-tag-manager VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 查找 Qt5
find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets)

# 源文件
set(SOURCES
    git-tag-manager-main.cpp
    git-tag-manager-window.cpp
    git-tag-repository.cpp
)

set(HEADERS
    git-tag-manager-window.h
    git-tag-repository.h
)

# 可执行文件
add_executable(${PROJECT_NAME}
    ${SOURCES}
    ${HEADERS}
)

# 链接 Qt 库
target_link_libraries(${PROJECT_NAME}
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
)

# 安装
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)

cmake_minimum_required(VERSION 3.20)
project(qt6c LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(QT6C_BUILD_SHARED "Build shared libraries (.so)" ON)
set(QT6C_LIB_TYPE STATIC)
if(QT6C_BUILD_SHARED)
    set(QT6C_LIB_TYPE SHARED)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(Qt6 OPTIONAL_COMPONENTS
    OpenGL OpenGLWidgets
    Svg SvgWidgets
    Multimedia MultimediaWidgets
    WebEngineCore WebEngineWidgets
)

# Runtime library (liveness handles, thread checks, event posting)
add_library(qt6c_rt ${QT6C_LIB_TYPE} src/qt6c_rt.cpp)
target_include_directories(qt6c_rt PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(qt6c_rt PUBLIC Qt6::Core)

function(qt6c_add_module pkg)
    cmake_parse_arguments(ARG "" "" "QT_LIBS;DEPS;EXTRA_SRCS" ${ARGN})
    set(src "${CMAKE_CURRENT_SOURCE_DIR}/src/gen/${pkg}_gen.cpp")
    if(NOT EXISTS "${src}")
        message(STATUS "Skipping ${pkg}: ${src} not found")
        return()
    endif()
    add_library(qt6c_${pkg} ${QT6C_LIB_TYPE} ${src} ${ARG_EXTRA_SRCS})
    target_include_directories(qt6c_${pkg}
        PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/gen
    )
    target_link_libraries(qt6c_${pkg} PUBLIC qt6c_rt ${ARG_DEPS} ${ARG_QT_LIBS})
endfunction()

qt6c_add_module(qtcore QT_LIBS Qt6::Core)
qt6c_add_module(qtgui
    QT_LIBS Qt6::Gui
    DEPS qt6c_qtcore
    EXTRA_SRCS src/qt6c_gui_manual.cpp
)
qt6c_add_module(qtwidgets
    QT_LIBS Qt6::Widgets
    DEPS qt6c_qtcore qt6c_qtgui
    EXTRA_SRCS src/qt6c_widgets_manual.cpp
)

if(Qt6OpenGL_FOUND)
    qt6c_add_module(qtopengl QT_LIBS Qt6::OpenGL DEPS qt6c_qtcore qt6c_qtgui)
endif()
if(Qt6OpenGLWidgets_FOUND AND TARGET qt6c_qtopengl)
    qt6c_add_module(qtopenglwidgets QT_LIBS Qt6::OpenGLWidgets DEPS qt6c_qtcore qt6c_qtgui qt6c_qtwidgets qt6c_qtopengl)
endif()
if(Qt6Svg_FOUND)
    qt6c_add_module(qtsvg QT_LIBS Qt6::Svg DEPS qt6c_qtcore qt6c_qtgui)
endif()
if(Qt6SvgWidgets_FOUND AND TARGET qt6c_qtsvg)
    qt6c_add_module(qtsvgwidgets QT_LIBS Qt6::SvgWidgets DEPS qt6c_qtcore qt6c_qtgui qt6c_qtwidgets qt6c_qtsvg)
endif()
if(Qt6Multimedia_FOUND)
    qt6c_add_module(qtmultimedia QT_LIBS Qt6::Multimedia DEPS qt6c_qtcore qt6c_qtgui)
endif()
if(Qt6MultimediaWidgets_FOUND AND TARGET qt6c_qtmultimedia)
    qt6c_add_module(qtmultimediawidgets QT_LIBS Qt6::MultimediaWidgets DEPS qt6c_qtcore qt6c_qtgui qt6c_qtwidgets qt6c_qtmultimedia)
endif()
if(Qt6WebEngineCore_FOUND)
    qt6c_add_module(qtwebenginecore QT_LIBS Qt6::WebEngineCore DEPS qt6c_qtcore qt6c_qtgui)
endif()
if(Qt6WebEngineWidgets_FOUND AND TARGET qt6c_qtwebenginecore)
    qt6c_add_module(qtwebenginewidgets QT_LIBS Qt6::WebEngineWidgets DEPS qt6c_qtcore qt6c_qtgui qt6c_qtwidgets qt6c_qtwebenginecore)
endif()

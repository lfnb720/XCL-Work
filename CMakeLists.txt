cmake_minimum_required(VERSION 3.24)
project(XCLWork VERSION 0.1.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(NOT DEFINED QT_ROOT)
    set(QT_ROOT "C:/Qt/6.12.0/msvc2022_64")
endif()
list(APPEND CMAKE_PREFIX_PATH "${QT_ROOT}")

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "src/*.cpp")
file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS "src/*.h")

add_executable(XCL-Work WIN32 ${SOURCES} ${HEADERS})

target_include_directories(XCL-Work PRIVATE src)
target_link_libraries(XCL-Work PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Network)
if(WIN32)
    target_link_libraries(XCL-Work PRIVATE user32)
endif()

target_sources(XCL-Work PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/app.qrc
    ${CMAKE_CURRENT_SOURCE_DIR}/res/app.rc
)

add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)
if(MSVC)
    target_compile_options(XCL-Work PRIVATE /utf-8 /W3)
endif()

set_target_properties(XCL-Work PROPERTIES OUTPUT_NAME "XCL-Work")

install(TARGETS XCL-Work RUNTIME DESTINATION .)

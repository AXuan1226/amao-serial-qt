cmake_minimum_required(VERSION 3.21)

project(AmaoSerialQt VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets SerialPort Core5Compat)

qt_add_executable(AmaoSerialQt
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/protocol.cpp
    src/protocol.h
    src/checksumdialog.cpp
    src/checksumdialog.h
    src/advanceddialog.cpp
    src/advanceddialog.h
    src/clockdialog.cpp
    src/clockdialog.h
    src/textdialog.cpp
    src/textdialog.h
    resources/resources.qrc
)

set_target_properties(AmaoSerialQt PROPERTIES WIN32_EXECUTABLE TRUE)
target_link_libraries(AmaoSerialQt PRIVATE
    Qt6::Widgets
    Qt6::SerialPort
    Qt6::Core5Compat
)

if(WIN32)
    target_sources(AmaoSerialQt PRIVATE app.rc)
endif()

option(AMAO_BUILD_TESTS "Build protocol unit tests" ON)
if(AMAO_BUILD_TESTS)
    find_package(Qt6 QUIET COMPONENTS Test)
    if(Qt6Test_FOUND)
        qt_add_executable(test_protocol
            tests/test_protocol.cpp
            src/protocol.cpp
            src/protocol.h
        )
        target_link_libraries(test_protocol PRIVATE
            Qt6::Core
            Qt6::Core5Compat
            Qt6::Test
        )
        target_include_directories(test_protocol PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src
        )
        enable_testing()
        add_test(NAME protocol COMMAND test_protocol)
    endif()
endif()

option(AMAO_BUILD_PREVIEW "Build dialog preview helper" OFF)
if(AMAO_BUILD_PREVIEW)
    qt_add_executable(dialog_preview
        tests/dialog_preview.cpp
        src/checksumdialog.cpp
        src/checksumdialog.h
        src/advanceddialog.cpp
        src/advanceddialog.h
        src/clockdialog.cpp
        src/clockdialog.h
        src/textdialog.cpp
        src/textdialog.h
        src/protocol.cpp
        src/protocol.h
        resources/resources.qrc
    )
    target_include_directories(dialog_preview PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(dialog_preview PRIVATE Qt6::Widgets Qt6::Core5Compat)
endif()

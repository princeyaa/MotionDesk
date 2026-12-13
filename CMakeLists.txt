cmake_minimum_required(VERSION 3.22)
project(MotionDesk VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/utf-8)
endif()
find_package(Qt6 6.9 REQUIRED COMPONENTS Widgets Quick QuickControls2 Multimedia Network Svg)
qt_standard_project_setup()
qt_add_executable(MotionDesk WIN32 MACOSX_BUNDLE
    src/main.cpp src/controller.cpp src/controller.h src/core.h
    src/startup.cpp src/startup.h src/platform.h)
target_link_libraries(MotionDesk PRIVATE Qt6::Widgets Qt6::Quick Qt6::QuickControls2
    Qt6::Multimedia Qt6::Network Qt6::Svg)
if(WIN32)
    target_sources(MotionDesk PRIVATE src/platform_win.cpp)
    target_link_libraries(MotionDesk PRIVATE user32)
elseif(APPLE)
    enable_language(OBJCXX)
    set_target_properties(MotionDesk PROPERTIES OBJCXX_STANDARD 17
        MACOSX_BUNDLE_GUI_IDENTIFIER io.github.princeyaa.MotionDesk
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION})
    target_sources(MotionDesk PRIVATE src/platform_mac.mm)
    target_link_libraries(MotionDesk PRIVATE "-framework AppKit" "-framework CoreGraphics"
        "-framework IOKit" "-framework CoreFoundation")
else()
    find_package(X11 REQUIRED COMPONENTS xcb)
    target_sources(MotionDesk PRIVATE src/platform_linux.cpp)
    target_link_libraries(MotionDesk PRIVATE X11::xcb)
endif()
qt_add_resources(MotionDesk resources PREFIX "/" FILES
    qml/Main.qml qml/Scene.qml qml/ActionButton.qml qml/Picker.qml
    assets/mark.svg assets/Ember.jpg assets/Solstice.jpg assets/Tide.jpg assets/Petal.jpg)
install(TARGETS MotionDesk BUNDLE DESTINATION . RUNTIME DESTINATION bin)
include(CTest)
if(BUILD_TESTING)
    add_executable(core_tests tests/core.cpp)
    target_include_directories(core_tests PRIVATE src)
    target_link_libraries(core_tests PRIVATE Qt6::Core)
    add_test(NAME core COMMAND core_tests)
    add_test(NAME smoke COMMAND MotionDesk --smoke-test)
    set_tests_properties(smoke PROPERTIES TIMEOUT 30 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
endif()

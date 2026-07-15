cmake_minimum_required(VERSION 3.16)

project(BarrySteamCleaner VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Core QuickControls2 QuickDialogs2 Gui)

qt_standard_project_setup(REQUIRES 6.10)

# Content of downloaded design from Figma to Qt or similar
if (EXISTS "${CMAKE_CURRENT_LIST_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/importedcontent)
endif()

qt_add_resources(RESOURCES
    resources.qrc
)

qt_add_executable(barrysteamcleaner
    main.cpp
    ${RESOURCES}
)

target_compile_definitions(barrysteamcleaner
    PRIVATE APP_VERSION="${PROJECT_VERSION}"
)

qt_add_qml_module(barrysteamcleaner
    URI BarrySteamCleaner
    QML_FILES
        qml/utils/FormatterUtil.qml
        qml/About.qml
        qml/AppList.qml
        qml/AppListFooter.qml
        qml/AppListHeader.qml
        qml/DeleteCard.qml
        qml/Icon.qml
        qml/IconButton.qml
        qml/Main.qml
    SOURCES
        managers/appmanager.h managers/appmanager.cpp
        models/steamitemlistmodel.h models/steamitemlistmodel.cpp
        utils/appinfo.h
        utils/shortcut.h
        utils/shortcutparser.h utils/shortcutparser.cpp
        utils/steamutil.cpp utils/steamutil.h
    RESOURCES
        resources.qrc
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(barrysteamcleaner PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.appBarrySteamCleaner
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(barrysteamcleaner
    PRIVATE Qt6::Quick Qt6::Core Qt6::QuickControls2 Qt6::QuickDialogs2 Qt6::Gui
)

install(TARGETS barrysteamcleaner
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

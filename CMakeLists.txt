cmake_minimum_required(VERSION 3.16)

project(NewQTScanApp VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick)

qt_standard_project_setup(REQUIRES 6.10)

# Content of downloaded design from Figma to Qt or similar
if (EXISTS "${CMAKE_CURRENT_LIST_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/importedcontent)
endif()

qt_add_executable(appNewQTScanApp
    main.cpp
)

# ─────────────────────────────────────────────────────────────────────────────
# QML-синглтоны (Theme, Router, ScanStore, ScanController).
# Должно идти ДО qt_add_qml_module, иначе Qt не пометит их как singleton.
# ─────────────────────────────────────────────────────────────────────────────
set_source_files_properties(
    model/ScanStore.qml
    view/Theme.qml
    controller/Router.qml
    controller/ScanController.qml
    PROPERTIES QT_QML_SINGLETON_TYPE TRUE
)

# ─────────────────────────────────────────────────────────────────────────────
# ДОБАВЛЯЕШЬ НОВУЮ СТРАНИЦУ ИЛИ КОМПОНЕНТ — впиши файл в этот список,
# затем добавь маршрут в controller/Router.qml.
# ─────────────────────────────────────────────────────────────────────────────
qt_add_qml_module(appNewQTScanApp
    URI NewQTScanApp
    QML_FILES
        # Точка входа
        Main.qml

        # MODEL — данные
        model/ScanStore.qml

        # CONTROLLER — навигация и логика
        controller/Router.qml
        controller/ScanController.qml

        # VIEW — каркас, тема, переиспользуемые компоненты
        view/AppShell.qml
        view/Theme.qml
        view/components/AppButton.qml
        view/components/ScanRow.qml

        # VIEW/PAGES — экраны
        view/pages/HomePage.qml
        view/pages/ScanPage.qml
        view/pages/HistoryPage.qml

    # Картинки/иконки/шрифты из assets/. Файлы доступны в QML как
    # "assets/images/logo.png" относительно любого qml-файла модуля.
    # RESOURCES
    #     assets/images/logo.png
    #     assets/icons/scan.svg
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(appNewQTScanApp PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.appNewQTScanApp
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appNewQTScanApp
    PRIVATE Qt6::Quick
)

install(TARGETS appNewQTScanApp
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

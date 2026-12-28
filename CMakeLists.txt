cmake_minimum_required(VERSION 3.16)

project(NewQTScanApp VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Network - отправка списка кодов на сервер (controller/HttpSender).
find_package(Qt6 REQUIRED COMPONENTS Quick Qml Network)

qt_standard_project_setup(REQUIRES 6.10)

# Content of downloaded design from Figma to Qt or similar
if (EXISTS "${CMAKE_CURRENT_LIST_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/importedcontent)
endif()

qt_add_executable(appNewQTScanApp
    main.cpp
)

# Чтобы сгенерированный Qt код регистрации типов и сами классы находили
# заголовки друг друга по короткому имени ("ScanStore.h", "AppSettings.h").
target_include_directories(appNewQTScanApp PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/model
    ${CMAKE_CURRENT_LIST_DIR}/controller
)

# QML-синглтоны, обязательно до qt_add_qml_module
set_source_files_properties(
    view/Theme.qml
    controller/ScanController.qml
    PROPERTIES QT_QML_SINGLETON_TYPE TRUE
)

# новые страницы дописывать сюда и в registerDefaultRoutes() (Router.cpp)
qt_add_qml_module(appNewQTScanApp
    URI NewQTScanApp

    # C++-типы, видимые из QML (QML_ELEMENT / QML_SINGLETON в заголовке).
    SOURCES
        # model
        model/ScanStore.h
        model/ScanStore.cpp
        model/AppSettings.h
        model/AppSettings.cpp

        # controller
        controller/Router.h
        controller/Router.cpp
        controller/ScanBroadcast.h
        controller/ScanBroadcast.cpp
        controller/FileExporter.h
        controller/FileExporter.cpp
        controller/FileImporter.h
        controller/FileImporter.cpp
        controller/HttpSender.h
        controller/HttpSender.cpp

    QML_FILES
        # Точка входа
        Main.qml

        # controller
        controller/ScanController.qml

        # view
        view/AppShell.qml
        view/NavigationHost.qml
        view/Theme.qml
        view/components/AppButton.qml
        view/components/AppCheckBox.qml
        view/components/AppTextField.qml
        view/components/ConfirmDialog.qml
        view/components/ScanRow.qml
        view/components/SettingsSection.qml
        view/components/Toast.qml

        # view/pages
        view/pages/HomePage.qml
        view/pages/HistoryPage.qml
        view/pages/SettingsPage.qml
        view/pages/QtyPage.qml
        view/pages/FilesPage.qml

    # Картинки/иконки/шрифты из assets/. Файлы доступны в QML как
    # "assets/images/logo.png" относительно любого qml-файла модуля.
    # RESOURCES
    #     assets/images/logo.png
    #     assets/icons/scan.svg
)

# Android: манифест, java-код и OpenSSL (без него не работает https).
# add_android_openssl_libraries() затирает QT_ANDROID_EXTRA_LIBS, свои
# библиотеки добавлять после неё через APPEND. Подробнее в android/README.md
if (ANDROID)
    set_property(TARGET appNewQTScanApp
        PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/android)

    # Имя пакета - по нему Android отличает приложение от других. Сменишь -
    # Android поставит его как НОВОЕ приложение, настройки старого не перейдут.
    # Название под иконкой ("1Sklad") - в android/AndroidManifest.xml (android:label).
    # Java-пакет ru.qtscan в android/src - это просто папка с кодом, он с
    # именем пакета приложения не обязан совпадать.
    set_target_properties(appNewQTScanApp PROPERTIES
        QT_ANDROID_PACKAGE_NAME "ru.en6ineer.sklad"
        QT_ANDROID_VERSION_NAME "1.0"
        QT_ANDROID_VERSION_CODE 1
    )

    # Путь можно переопределить: -DANDROID_OPENSSL_DIR=/путь/к/android_openssl
    set(ANDROID_OPENSSL_DIR "${CMAKE_CURRENT_LIST_DIR}/lib/android_openssl"
        CACHE PATH "Папка с репозиторием KDAB/android_openssl")

    if (EXISTS "${ANDROID_OPENSSL_DIR}/android_openssl.cmake")
        include("${ANDROID_OPENSSL_DIR}/android_openssl.cmake")
        add_android_openssl_libraries(appNewQTScanApp)
        message(STATUS "Android OpenSSL подключён: ${ANDROID_OPENSSL_DIR}")
    else()
        message(WARNING
            "Android OpenSSL не найден в ${ANDROID_OPENSSL_DIR}. "
            "Приложение соберётся, но https:// работать не будет — только http://. "
            "Положи туда https://github.com/KDAB/android_openssl "
            "или укажи путь через -DANDROID_OPENSSL_DIR=...")
    endif()
endif()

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
    PRIVATE Qt6::Quick Qt6::Qml Qt6::Network
)

install(TARGETS appNewQTScanApp
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

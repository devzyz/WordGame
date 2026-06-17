cmake_minimum_required(VERSION 3.16)

project(WordGame VERSION 0.1 LANGUAGES CXX C)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Sql Network)

set_source_files_properties(basic/BasicConfig.qml basic/AppRouter.qml basic/AppToast.qml
    PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_executable(appWordGame
    main.cpp
    cpp/database/DatabaseManager.h
    cpp/database/DatabaseManager.cpp

    cpp/database/BooksManager.h
    cpp/database/WordsManager.h
    cpp/database/BooksManager.cpp
    cpp/database/WordsManager.cpp
    cpp/network/httpmgr.h
    cpp/network/httpmgr.cpp
    cpp/network/httpcore.h
    cpp/network/httpcore.cpp
    cpp/auth/authmgr.h
    cpp/auth/authmgr.cpp
    cpp/auth/tokenstore.h
    cpp/auth/tokenstore.cpp
    cpp/auth/tokenrefresher.h
    cpp/auth/tokenrefresher.cpp
    cpp/book/bookmgr.h
    cpp/book/bookmgr.cpp
    cpp/competition/competitionmgr.h
    cpp/competition/competitionmgr.cpp
    cpp/resource/resourcemgr.h
    cpp/resource/resourcemgr.cpp
)

qt_add_qml_module(appWordGame
    URI WordGame
    VERSION 1.0
    RESOURCE_PREFIX /
    QML_FILES main.qml
    QML_FILES commonUI/WordGameWindow.qml
    QML_FILES bottomPage/BottomPage.qml
    QML_FILES topPage/TopPage.qml
    QML_FILES rightMainPage/RightMainPage.qml
    QML_FILES leftMenuPage/LeftMenuPage.qml
    RESOURCES Resources/res.qrc
    QML_FILES commonUI/ShaderImage.qml
    QML_FILES basic/BasicConfig.qml
    QML_FILES basic/AppRouter.qml
    QML_FILES basic/AppToast.qml
    RESOURCES basic/qmldir
    QML_FILES rightMainPage/rightPage/HomePage.qml
    QML_FILES rightMainPage/rightPage/PracticePage.qml
    QML_FILES rightMainPage/rightPage/CompetitionPage.qml
    QML_FILES rightMainPage/rightPage/SettingPage.qml
    QML_FILES topPage/childrenQml/MinMaxClose.qml
    QML_FILES topPage/childrenQml/MenuIconRect.qml
    QML_FILES topPage/childrenQml/LoginRect.qml
    QML_FILES topPage/childrenQml/BackItem.qml
    QML_FILES popup/loginPopup/ClientIconName.qml
    QML_FILES popup/loginPopup/RegisterPopup.qml
    QML_FILES commonUI/MyTextField.qml
    QML_FILES commonUI/MyLabel.qml
    QML_FILES popup/loginPopup/FPassWordAndRegister.qml
    QML_FILES commonUI/MyBottom.qml
    QML_FILES popup/LoginPopup.qml
    QML_FILES commonUI/MyWordBank.qml
    QML_FILES rightMainPage/WordGamePage.qml
    QML_FILES rightMainPage/gamePage/WordInputItem.qml
    QML_FILES rightMainPage/gamePage/WordTranslateItem.qml
    QML_FILES commonUI/MyToolTip.qml
    QML_FILES bottomPage/childrenQml/WordShowItem.qml
    QML_FILES rightMainPage/rightPage/practiceChildrenQml/AddBooksItem.qml
    QML_FILES rightMainPage/rightPage/practiceChildrenQml/BookImportPopup.qml
    QML_FILES rightMainPage/rightPage/practiceChildrenQml/TopMenuItem.qml
    QML_FILES commonUI/MyDialog.qml
    QML_FILES commonUI/MyButton.qml
    QML_FILES commonUI/MyCheckBox.qml
    QML_FILES commonUI/ModeSelectItem.qml
    QML_FILES commonUI/SyncProgressBar.qml
    QML_FILES rightMainPage/gamePage/TopControlItem.qml
    QML_FILES commonUI/Toast.qml
    QML_FILES rightMainPage/rightPage/settingChildrenQml/TopMenuItem.qml
    SOURCES cpp/utils/singleton.h cpp/utils/singleton.cpp
    SOURCES cpp/user/usermgr.h cpp/user/usermgr.cpp
    SOURCES cpp/user/userdata.h cpp/user/userdata.cpp
    SOURCES cpp/utils/const.h cpp/utils/const.cpp
    SOURCES cpp/utils/configmgr.h cpp/utils/configmgr.cpp
    RESOURCES config.ini
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(appWordGame PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.appWordGame
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appWordGame PRIVATE Qt6::Quick Qt6::Sql Qt6::Network)

set(CLIENT_MIGRATION_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/migrations/local_meta.sql"
    "${CMAKE_CURRENT_SOURCE_DIR}/migrations/books.sql"
    "${CMAKE_CURRENT_SOURCE_DIR}/migrations/words.sql"
    "${CMAKE_CURRENT_SOURCE_DIR}/migrations/book_words.sql"
    "${CMAKE_CURRENT_SOURCE_DIR}/migrations/user_word_books.sql"
    "${CMAKE_CURRENT_SOURCE_DIR}/migrations/user_book_word_changes.sql"
    "${CMAKE_CURRENT_SOURCE_DIR}/migrations/local_user_sync_state.sql"
    "${CMAKE_CURRENT_SOURCE_DIR}/migrations/competition_events.sql"
    "${CMAKE_CURRENT_SOURCE_DIR}/migrations/competition_records.sql"
    "${CMAKE_CURRENT_SOURCE_DIR}/migrations/competition_record_words.sql"
    "${CMAKE_CURRENT_SOURCE_DIR}/migrations/user_competition_ratings.sql"
)

set(CLIENT_SEED_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/seeds/book_seed.db"
)

add_custom_command(TARGET appWordGame POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:appWordGame>/migrations"
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:appWordGame>/seeds"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CLIENT_MIGRATION_FILES}
        "$<TARGET_FILE_DIR:appWordGame>/migrations"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CLIENT_SEED_FILES}
        "$<TARGET_FILE_DIR:appWordGame>/seeds"
)

include(GNUInstallDirs)
install(TARGETS appWordGame
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES ${CLIENT_MIGRATION_FILES} DESTINATION migrations)
install(FILES ${CLIENT_SEED_FILES} DESTINATION seeds)
install(FILES config.ini DESTINATION .)

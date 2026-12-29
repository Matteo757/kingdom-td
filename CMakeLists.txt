cmake_minimum_required(VERSION 3.21)
project(kingdom-td LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGLWidgets Multimedia SerialPort Test)

add_library(ktd_core STATIC
    src/Path.cpp
    src/RouteBounds.cpp
    src/Enemy.cpp
    src/Tower.cpp
    src/Projectile.cpp
    src/Soldier.cpp
    src/Farmers.cpp
    src/Smith.cpp
    src/Prices.cpp
    src/TowerFactory.cpp
    src/BarracksTower.cpp
    src/Player.cpp
    src/EnemyFactory.cpp
    src/WaveManager.cpp
    src/Game.cpp
    src/WaveFactory.cpp
    src/LevelLoader.cpp
    src/SlotMenu.cpp
    src/RangeSelection.cpp
    src/ObjModel.cpp
    src/BoardProtocol.cpp
)
find_package(Threads REQUIRED)

target_include_directories(ktd_core PUBLIC include)
target_include_directories(ktd_core PRIVATE third_party)   # nlohmann/json (single header, MIT)
target_link_libraries(ktd_core PUBLIC Threads::Threads)

file(GLOB GAMEVIEW_SOURCES CONFIGURE_DEPENDS src/GameView*.cpp)

add_executable(kingdom-td
    src/main.cpp
    resources.qrc
    src/MainWindow.cpp
    src/MenuPanel.cpp
    src/GameFont.cpp
    src/StartScreen.cpp
    src/SwordView.cpp
    ${GAMEVIEW_SOURCES}
    src/MusicPlayer.cpp
    src/SoundPlayer.cpp
    src/ControlBoard.cpp
    include/ktd/MainWindow.h
    include/ktd/MenuPanel.h
    include/ktd/GameFont.h
    include/ktd/StartScreen.h
    include/ktd/SwordView.h
    include/ktd/GameView.h
    include/ktd/MusicPlayer.h
    include/ktd/SoundPlayer.h
    include/ktd/ControlBoard.h
)
target_link_libraries(kingdom-td PRIVATE ktd_core Qt6::Widgets Qt6::OpenGLWidgets Qt6::Multimedia Qt6::SerialPort)

# De levelbestanden (JSON) worden naast het programma gezet; het programma leest ze bij het starten.
add_custom_command(TARGET kingdom-td POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets/levels $<TARGET_FILE_DIR:kingdom-td>/levels
    VERBATIM)

# De muziekmap komt ook naast het programma te staan.
add_custom_command(TARGET kingdom-td POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets/music $<TARGET_FILE_DIR:kingdom-td>/music
    VERBATIM)

enable_testing()
add_subdirectory(tests)
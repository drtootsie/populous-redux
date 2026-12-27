cmake_minimum_required(VERSION 3.16)
project(populous_redux VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SDL2 REQUIRED)
find_package(SDL2_mixer QUIET)

set(SOURCES
    src/main.cpp
)

if(CMAKE_SYSTEM_NAME STREQUAL "WindowsStore")
    add_executable(populous_redux WIN32 ${SOURCES})
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/uwp/Package.appxmanifest
        ${CMAKE_CURRENT_BINARY_DIR}/Package.appxmanifest
        COPYONLY
    )
    file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/uwp/Assets DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
else()
    add_executable(populous_redux ${SOURCES})
endif()

target_include_directories(populous_redux PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${SDL2_INCLUDE_DIRS}
)

if(TARGET SDL2::SDL2)
    target_link_libraries(populous_redux PRIVATE
        $<TARGET_NAME_IF_EXISTS:SDL2::SDL2main>
        SDL2::SDL2
    )
else()
    target_link_libraries(populous_redux PRIVATE ${SDL2_LIBRARIES})
endif()

if(TARGET SDL2_mixer::SDL2_mixer)
    target_link_libraries(populous_redux PRIVATE SDL2_mixer::SDL2_mixer)
endif()

if(MSVC)
    target_compile_options(populous_redux PRIVATE /W4)
else()
    target_compile_options(populous_redux PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(test_terrain_sim tests/test_terrain_sim.cpp)
    target_include_directories(test_terrain_sim PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(test_terrain_sim PRIVATE /W4)
    else()
        target_compile_options(test_terrain_sim PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME TerrainSimTests COMMAND test_terrain_sim)

    add_executable(test_settlement_sim tests/test_settlement_sim.cpp)
    target_include_directories(test_settlement_sim PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(test_settlement_sim PRIVATE /W4)
    else()
        target_compile_options(test_settlement_sim PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME SettlementSimTests COMMAND test_settlement_sim)

    add_executable(test_magnet_dandori tests/test_magnet_dandori.cpp)
    target_include_directories(test_magnet_dandori PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(test_magnet_dandori PRIVATE /W4)
    else()
        target_compile_options(test_magnet_dandori PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME MagnetDandoriTests COMMAND test_magnet_dandori)

    add_executable(test_bastions_knights tests/test_bastions_knights.cpp)
    target_include_directories(test_bastions_knights PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(test_bastions_knights PRIVATE /W4)
    else()
        target_compile_options(test_bastions_knights PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME BastionsKnightsTests COMMAND test_bastions_knights)

    add_executable(test_mana_earth_disasters tests/test_mana_earth_disasters.cpp)
    target_include_directories(test_mana_earth_disasters PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(test_mana_earth_disasters PRIVATE /W4)
    else()
        target_compile_options(test_mana_earth_disasters PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME ManaEarthDisastersTests COMMAND test_mana_earth_disasters)

    add_executable(test_fire_blessings tests/test_fire_blessings.cpp)
    target_include_directories(test_fire_blessings PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(test_fire_blessings PRIVATE /W4)
    else()
        target_compile_options(test_fire_blessings PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME FireBlessingsTests COMMAND test_fire_blessings)

    add_executable(test_xbox_cert tests/test_xbox_cert.cpp)
    target_include_directories(test_xbox_cert PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(test_xbox_cert PRIVATE /W4)
    else()
        target_compile_options(test_xbox_cert PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME XboxCertTests COMMAND test_xbox_cert)

    add_executable(test_game_feel tests/test_game_feel.cpp)
    target_include_directories(test_game_feel PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src ${SDL2_INCLUDE_DIRS})
    target_compile_definitions(test_game_feel PRIVATE SDL_MAIN_HANDLED)
    if(TARGET SDL2::SDL2)
        target_link_libraries(test_game_feel PRIVATE SDL2::SDL2)
    else()
        target_link_libraries(test_game_feel PRIVATE ${SDL2_LIBRARIES})
    endif()
    if(MSVC)
        target_compile_options(test_game_feel PRIVATE /W4)
    else()
        target_compile_options(test_game_feel PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME GameFeelTests COMMAND test_game_feel)

    add_executable(test_achievements tests/test_achievements.cpp)
    target_include_directories(test_achievements PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(test_achievements PRIVATE /W4)
    else()
        target_compile_options(test_achievements PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME AchievementsTests COMMAND test_achievements)

    add_executable(test_armageddon tests/test_armageddon.cpp)
    target_include_directories(test_armageddon PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(test_armageddon PRIVATE /W4)
    else()
        target_compile_options(test_armageddon PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME ArmageddonTests COMMAND test_armageddon)
endif()


cmake_minimum_required(VERSION 3.20)

project(MusicLibraryManager
    VERSION 1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(MusicLibraryManager
    Cpp_MusicManager_Personal.cpp
)

target_include_directories(MusicLibraryManager PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

option(BUILD_MUSICCRATE "Build the Qt Widgets desktop application" OFF)

if(BUILD_MUSICCRATE)
    find_package(Qt6 6.12.1 REQUIRED COMPONENTS Widgets)

    add_executable(MusicCrate
        app/MusicCrateMain.cpp
    )

    target_link_libraries(MusicCrate PRIVATE Qt6::Widgets)
endif()

include(CTest)

if(BUILD_TESTING)
    add_executable(ListTests
        tests/ListTests.cpp
    )

    target_include_directories(ListTests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_test(NAME ListTests COMMAND ListTests)

    add_executable(DomainModelTests
        tests/DomainModelTests.cpp
    )

    target_include_directories(DomainModelTests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_test(NAME DomainModelTests COMMAND DomainModelTests)

    add_executable(MusicCollectionTests
        tests/MusicCollectionTests.cpp
        domain/MusicCollection.cpp
    )

    target_include_directories(MusicCollectionTests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_test(NAME MusicCollectionTests COMMAND MusicCollectionTests)
endif()

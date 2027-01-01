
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
        app/MainWindow.cpp
        app/MainWindow.h
        app/CrateSortFilterProxyModel.cpp
        app/CrateSortFilterProxyModel.h
        application/CatalogService.cpp
        application/IdAllocator.cpp
        domain/MusicCollection.cpp
        domain/ListeningCollection.cpp
    )

    target_include_directories(MusicCrate PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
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

    add_executable(CatalogServiceTests
        tests/CatalogServiceTests.cpp
        application/CatalogService.cpp
        application/IdAllocator.cpp
        domain/MusicCollection.cpp
        domain/ListeningCollection.cpp
    )

    target_include_directories(CatalogServiceTests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_test(NAME CatalogServiceTests COMMAND CatalogServiceTests)

    add_executable(IdAllocatorTests
        tests/IdAllocatorTests.cpp
        application/IdAllocator.cpp
        domain/MusicCollection.cpp
        domain/ListeningCollection.cpp
    )

    target_include_directories(IdAllocatorTests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_test(NAME IdAllocatorTests COMMAND IdAllocatorTests)

    add_executable(WishlistCollectionTests
        tests/WishlistCollectionTests.cpp
        domain/WishlistCollection.cpp
    )

    target_include_directories(WishlistCollectionTests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_test(NAME WishlistCollectionTests COMMAND WishlistCollectionTests)

    add_executable(WishlistServiceTests
        tests/WishlistServiceTests.cpp
        application/WishlistService.cpp
        domain/WishlistCollection.cpp
    )

    target_include_directories(WishlistServiceTests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_test(NAME WishlistServiceTests COMMAND WishlistServiceTests)

    add_executable(ListeningCollectionTests
        tests/ListeningCollectionTests.cpp
        domain/ListeningCollection.cpp
    )

    target_include_directories(ListeningCollectionTests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_test(NAME ListeningCollectionTests COMMAND ListeningCollectionTests)

    add_executable(ListeningServiceTests
        tests/ListeningServiceTests.cpp
        application/ListeningService.cpp
        domain/ListeningCollection.cpp
        domain/MusicCollection.cpp
    )

    target_include_directories(ListeningServiceTests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_test(NAME ListeningServiceTests COMMAND ListeningServiceTests)

    add_executable(DiscoveryServiceTests
        tests/DiscoveryServiceTests.cpp
        application/DiscoveryService.cpp
        domain/ListeningCollection.cpp
        domain/MusicCollection.cpp
    )

    target_include_directories(DiscoveryServiceTests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_test(NAME DiscoveryServiceTests COMMAND DiscoveryServiceTests)

    if(BUILD_MUSICCRATE)
        find_package(Qt6 6.12.1 QUIET COMPONENTS Test)

        if(Qt6Test_FOUND)
            add_executable(CrateSortFilterProxyModelTests
                tests/CrateSortFilterProxyModelTests.cpp
                app/CrateSortFilterProxyModel.cpp
                app/CrateSortFilterProxyModel.h
            )

            set_target_properties(CrateSortFilterProxyModelTests PROPERTIES
                AUTOMOC ON
            )

            target_include_directories(CrateSortFilterProxyModelTests PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}
            )

            target_link_libraries(CrateSortFilterProxyModelTests PRIVATE
                Qt6::Test
                Qt6::Gui
            )

            add_test(
                NAME CrateSortFilterProxyModelTests
                COMMAND CrateSortFilterProxyModelTests
            )
        else()
            message(STATUS
                "Qt6 Test not found; CrateSortFilterProxyModelTests will not be built."
            )
        endif()
    endif()
endif()

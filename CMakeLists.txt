cmake_minimum_required(VERSION 3.16)

project(PathViz VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# Grid and algorithms (Qt Core only), shared by the app and the tests
set(CORE_SOURCES
    grid.cpp
    grid.h
    searchtimer.cpp
    searchtimer.h
    algorithms/gridalgorithm.cpp
    algorithms/gridalgorithm.h
    algorithms/algorithmregistry.cpp
    algorithms/algorithmregistry.h
    algorithms/bfs.cpp
    algorithms/bfs.h
    algorithms/bestfirstsearch.cpp
    algorithms/bestfirstsearch.h
    algorithms/dijkstra.cpp
    algorithms/dijkstra.h
    algorithms/astar.cpp
    algorithms/astar.h
    algorithms/greedybestfirst.cpp
    algorithms/greedybestfirst.h
    algorithms/dfs.cpp
    algorithms/dfs.h
    algorithms/bidirectionalbfs.cpp
    algorithms/bidirectionalbfs.h
    algorithms/recursivebacktracker.cpp
    algorithms/recursivebacktracker.h
    algorithms/prim.cpp
    algorithms/prim.h
    algorithms/kruskal.cpp
    algorithms/kruskal.h
    algorithms/recursivedivision.cpp
    algorithms/recursivedivision.h
    algorithms/wilson.cpp
    algorithms/wilson.h
    layouts.cpp
    layouts.h
)

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    gridview.cpp
    gridview.h
    raceview.cpp
    raceview.h
    codeview.cpp
    codeview.h
    codedrawer.cpp
    codedrawer.h
    ${CORE_SOURCES}
    resources/resource.qrc
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(PathViz MANUAL_FINALIZATION ${PROJECT_SOURCES})
else()
    add_executable(PathViz ${PROJECT_SOURCES})
endif()

target_include_directories(PathViz PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(PathViz PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

set_target_properties(PathViz PROPERTIES
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(PathViz)
endif()

# --- Tests: cmake --build <dir> && ctest --test-dir <dir> --output-on-failure ---
option(PATHVIZ_BUILD_TESTS "Build the algorithm correctness tests" ON)
if(PATHVIZ_BUILD_TESTS)
    enable_testing()
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Test)
    add_executable(tst_algorithms tests/tst_algorithms.cpp ${CORE_SOURCES})
    target_include_directories(tst_algorithms PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(tst_algorithms PRIVATE
        Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Test)
    add_test(NAME tst_algorithms COMMAND tst_algorithms)
endif()

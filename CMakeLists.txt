cmake_minimum_required(VERSION 3.15)
project(ParkingManagementSystem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(parking_core
    src/parking.cpp
)
target_include_directories(parking_core PUBLIC include)

add_executable(parking_app
    src/main.cpp
)
target_link_libraries(parking_app PRIVATE parking_core)

add_executable(parking_tests
    tests/test_parking.cpp
)
target_link_libraries(parking_tests PRIVATE parking_core)

enable_testing()
add_test(NAME parking_tests COMMAND parking_tests)

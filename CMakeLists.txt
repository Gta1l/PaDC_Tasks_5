cmake_minimum_required(VERSION 3.20)
project(PaDC_Task_8 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MSVC)
    add_compile_options(/O2 /W4)
else()
    add_compile_options(-O2 -march=native -Wall -Wextra)
endif()

find_package(Threads REQUIRED)


add_executable(PaDC_Task_8
        main.cpp
        SensorGenerator.cpp
        Dispatcher.cpp
        ProcessingPool.cpp
        ResultAggregator.cpp
        StorageWriter.cpp
)

target_include_directories(PaDC_Task_8 PRIVATE include)
target_link_libraries(PaDC_Task_8 PRIVATE Threads::Threads)

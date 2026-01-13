cmake_minimum_required(VERSION 3.14)
project(Projet_OpenCV_CMake)


set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(OpenCV REQUIRED)

include_directories(include ${OpenCV_INCLUDE_DIRS})


add_executable(Projet_OpenCV_CMake
        include/binary_code.hpp
        include/Label_recognition.h
        include/retriveSymbol.h
        include/binary_code.hpp
        src/binary_code.cpp
        src/retriveSymbol.cpp
        src/warpping.cpp
        src/main.cpp
        src/Label_recognition.cpp
)
# src/main_test_opencv.cpp

target_link_libraries(Projet_OpenCV_CMake ${OpenCV_LIBS})


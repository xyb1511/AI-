cmake_minimum_required(VERSION 3.4.1)

project(PlaneSimulator)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11 -Wall -O2")

add_library(HelloJni SHARED
    game_engine.cpp
    renderer.cpp
    jni_bridge.cpp
)

target_link_libraries(HelloJni
    GLESv2
    log
)
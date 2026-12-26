cmake_minimum_required(VERSION 4.0)

project("engine")

add_library(${PROJECT_NAME} STATIC "source/math.cpp")
target_include_directories(${PROJECT_NAME} PUBLIC "include" PRIVATE "source")
target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_23)
add_subdirectory("source/platform")

add_subdirectory("examples/simple")

install(TARGETS ${PROJECT_NAME})
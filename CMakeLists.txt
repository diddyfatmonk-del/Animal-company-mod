cmake_minimum_required(VERSION 3.22.1)
project(animal_company_modmenu LANGUAGES CXX)

add_library(animalmod SHARED
    jni/mod_menu.cpp
)

target_compile_features(animalmod PRIVATE cxx_std_17)
target_compile_options(animalmod PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(animalmod PRIVATE log)

cmake_minimum_required(VERSION 4.0)
project(kms_me C)

set(CMAKE_C_STANDARD 11)

add_executable(kms_me main.c
        functions.c
        functions.h)

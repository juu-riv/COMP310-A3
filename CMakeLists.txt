cmake_minimum_required(VERSION 3.28)
project(A3)

set(CMAKE_CXX_STANDARD 20)

add_executable(A3 main.cpp
        src/interpreter.h
        src/interpreter.c
        src/shellmemory.h
        src/shellmemory.c
        src/pcb.h
        src/pcb.c
        src/queue.h
        src/queue.c
        src/schedule_policy.h
        src/schedule_policy.c
)
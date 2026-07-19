cmake_minimum_required(VERSION 3.14)
project(TLab CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Включаем оптимизацию для релизной сборки
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -Wall -Wextra -pthread")

# Собираем исходники
set(SOURCES
        main.cpp
        engine.cpp
        preprocessor.cpp
)

add_executable(pagerank ${SOURCES})
target_link_libraries(pagerank PRIVATE pthread)
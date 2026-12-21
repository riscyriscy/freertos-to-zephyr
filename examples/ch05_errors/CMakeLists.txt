cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(ch05_errors LANGUAGES C)
# CASE selects one mistake: cmake -DCASE=1 ...
target_compile_definitions(app PRIVATE CASE=${CASE})
target_sources(app PRIVATE src/main.c)

cmake_minimum_required(VERSION 3.20)
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
project(freertos_examples LANGUAGES C ASM)

# The same processor as Zephyr's mps2/an386: Cortex-M4, soft float
set(CPU -mcpu=cortex-m4 -mthumb -mfloat-abi=soft)
add_compile_options(${CPU} -Os -ffunction-sections -fdata-sections -Wall -Wextra -g)
add_link_options(${CPU} -specs=nano.specs -specs=nosys.specs -T${CMAKE_CURRENT_SOURCE_DIR}/platform/link.ld
                 -Wl,--gc-sections)

set(KERNEL "${CMAKE_CURRENT_SOURCE_DIR}/../../../modules/freertos-kernel")
add_library(freertos STATIC
    ${KERNEL}/tasks.c ${KERNEL}/queue.c ${KERNEL}/list.c ${KERNEL}/timers.c
    ${KERNEL}/event_groups.c ${KERNEL}/stream_buffer.c
    ${KERNEL}/portable/GCC/ARM_CM3/port.c ${KERNEL}/portable/MemMang/heap_4.c)
target_include_directories(freertos PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR} ${KERNEL}/include ${KERNEL}/portable/GCC/ARM_CM3)
target_compile_options(freertos PRIVATE -w)

add_library(platform STATIC platform/platform.c platform/startup.c)
target_include_directories(platform PUBLIC platform)
target_link_libraries(platform PUBLIC freertos)

function(rtos_program name)
    add_executable(${name} ${ARGN})
    target_link_libraries(${name} PRIVATE platform freertos)
    set_target_properties(${name} PROPERTIES SUFFIX .elf)
    target_link_options(${name} PRIVATE -Wl,-Map=${name}.map)
endfunction()

add_subdirectory(sampler)
add_subdirectory(bench)
add_subdirectory(../ch17_port/freertos port)

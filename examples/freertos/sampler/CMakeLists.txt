rtos_program(sampler src/main.c ${CMAKE_CURRENT_SOURCE_DIR}/../../../modules/ringbuf/src/ringbuf.c)
target_include_directories(sampler PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../modules/ringbuf/include)

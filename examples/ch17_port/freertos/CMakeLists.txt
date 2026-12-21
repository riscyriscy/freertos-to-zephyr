rtos_program(port_freertos ${CMAKE_CURRENT_SOURCE_DIR}/osal_freertos.c ${CMAKE_CURRENT_SOURCE_DIR}/../core/sampler_core.c
             ${CMAKE_CURRENT_SOURCE_DIR}/../../../modules/ringbuf/src/ringbuf.c)
target_include_directories(port_freertos PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../core ${CMAKE_CURRENT_SOURCE_DIR}/../../../modules/ringbuf/include)

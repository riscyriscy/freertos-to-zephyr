if(CONFIG_RINGBUF)
  # Library named after this directory, compiled with Zephyr's flags, linked into the image
  zephyr_library()
  zephyr_library_sources(src/ringbuf.c)
  # Global: every Zephyr target, including app, sees ringbuf.h
  zephyr_include_directories(include)
endif()

add_library(nbus STATIC src/nbus_lib.c include/nbus.h)

target_include_directories(nbus PUBLIC include)
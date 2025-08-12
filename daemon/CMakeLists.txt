add_executable(nbus-daemon src/nbus-daemon.c)

target_link_libraries(nbus-daemon PRIVATE nbus)
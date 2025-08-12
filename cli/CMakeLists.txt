add_executable(nbus-cli src/nbus-cli.c)

target_link_libraries(nbus-cli PRIVATE nbus)

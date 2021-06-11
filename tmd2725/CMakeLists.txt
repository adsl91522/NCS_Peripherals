# Browan Communications Inc.

FILE(GLOB c_files ./*.c)
target_sources(app PRIVATE ${c_files})
target_include_directories(app PRIVATE ./)

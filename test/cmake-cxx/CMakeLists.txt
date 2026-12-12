cmake_minimum_required(VERSION 3.16)
project(flexlib_cmake_cxx C CXX)

add_subdirectory("${FLEXLIB_DIR}" flexlib)

add_executable(app "${CMAKE_CURRENT_LIST_DIR}/../consumer/main.c"
                   "${CMAKE_CURRENT_LIST_DIR}/../consumer/cxx.cpp")
target_compile_definitions(app PRIVATE CONSUMER_CXX)
target_link_libraries(app PRIVATE flexlib::cxx flexlib::nn)

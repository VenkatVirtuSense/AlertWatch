cmake_minimum_required (VERSION 3.5.1)
project (echo_cancellation_test)

find_package (Qt5Core REQUIRED)

add_executable (echo_cancellation_test main.cpp)

target_compile_options (echo_cancellation_test PUBLIC
-std=c++1z
-O2
)

target_link_libraries (echo_cancellation_test Qt5::Core)

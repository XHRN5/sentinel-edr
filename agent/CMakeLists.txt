cmake_minimum_required(VERSION 3.20)
project(SentinelEDR LANGUAGES CXX VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
  add_compile_options(/W4 /utf-8)
endif()

add_executable(edr_agent src/main.cpp src/process.cpp src/monitor.cpp)
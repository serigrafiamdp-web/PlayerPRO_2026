
cmake_minimum_required (VERSION 3.15)
project (PlayerPRO)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/Zc:preprocessor)
endif()
set (PlayerPRO_VERSION_MAJOR 6)
set (PlayerPRO_VERSION_MINOR 0)
set (PlayerPRO_VERSION_MICRO 0)

add_subdirectory (MADDriver.source)
add_subdirectory (Examples)


if(WIN32)
    add_subdirectory(WindowsEditor)
endif()

cmake_minimum_required(VERSION 3.16)
project(WaveFunctionCollapse)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find GDI+ for bitmap handling
find_library(GDIPLUS_LIBRARY gdiplus)

# Include tinyxml2
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# Source files
set(SOURCES
    main.cpp
    Model.cpp
    OverlappingModel.cpp
    SimpleTiledModel.cpp
    BitmapHelper.cpp
    tinyxml2.cpp
)

# Header files
set(HEADERS
    Model.h
    OverlappingModel.h
    SimpleTiledModel.h
    BitmapHelper.h
    tinyxml2.h
)

add_executable(WaveFunctionCollapse ${SOURCES} ${HEADERS})

target_link_libraries(WaveFunctionCollapse ${GDIPLUS_LIBRARY})

# Copy resources to build directory
add_custom_command(TARGET WaveFunctionCollapse POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/../samples $<TARGET_FILE_DIR:WaveFunctionCollapse>/samples
)

add_custom_command(TARGET WaveFunctionCollapse POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/../tilesets $<TARGET_FILE_DIR:WaveFunctionCollapse>/tilesets
)

add_custom_command(TARGET WaveFunctionCollapse POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
    ${CMAKE_SOURCE_DIR}/../samples.xml $<TARGET_FILE_DIR:WaveFunctionCollapse>/samples.xml
)

# Expose the unit code as a header-only library.
cmake_minimum_required(VERSION 3.20)
project(astro_units LANGUAGES CXX)

add_library(astro_units INTERFACE)
target_include_directories(astro_units INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(astro_units INTERFACE cxx_std_23)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    # Compile every header at least once. This also gives clangd a compile command for them.
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
    file(GLOB_RECURSE headers RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/include" CONFIGURE_DEPENDS "include/*.h")
    list(TRANSFORM headers REPLACE "(.+)" "#include \"\\1\"\n")
    string(JOIN "" includes ${headers})
    file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/check_headers.cpp" CONTENT "${includes}")
    add_library(check_headers OBJECT "${CMAKE_CURRENT_BINARY_DIR}/check_headers.cpp")
    target_link_libraries(check_headers PRIVATE astro_units)

    include(CTest)
    if(BUILD_TESTING)
        add_subdirectory(tests)
    endif()
endif()

cmake_minimum_required(VERSION 3.18)
project(BloomCore VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(BloomCore SHARED
    src/log.cpp
    src/module.cpp
    src/compat.cpp
    src/factory.cpp
    src/extension.cpp
    src/animation.cpp
    src/resources.cpp
    src/api.cpp
    src/crash.cpp
    src/actions.cpp)
target_include_directories(BloomCore PUBLIC include)
target_compile_options(BloomCore PRIVATE -Wall -Wextra -Werror -fvisibility=hidden)
target_link_libraries(BloomCore PRIVATE ${CMAKE_DL_LIBS})
if(ANDROID)
    target_sources(BloomCore PRIVATE src/runtime_android.cpp)
    option(BLOOMCORE_DOBBY "Fetch Dobby and enable hooks" ON)
    if(BLOOMCORE_DOBBY)
        enable_language(C ASM)
        include(FetchContent)
        FetchContent_Declare(dobby
            GIT_REPOSITORY https://github.com/jmpews/Dobby
            GIT_TAG acc7ee0a368b63d50daf09f047ba18801d8d55fa)
        FetchContent_GetProperties(dobby)
        if(NOT dobby_POPULATED)
            FetchContent_Populate(dobby)
            # Dobby uses Apple-only "@PAGE" syntax in this file; Android needs ELF syntax.
            set(bridge ${dobby_SOURCE_DIR}/source/TrampolineBridge/ClosureTrampolineBridge/arm64/closure_bridge_arm64.asm)
            file(READ ${bridge} asm)
            string(REPLACE "cdecl(common_closure_bridge_handler)@PAGEOFF" ":lo12:cdecl(common_closure_bridge_handler)" asm "${asm}")
            string(REPLACE "cdecl(common_closure_bridge_handler)@PAGE" "cdecl(common_closure_bridge_handler)" asm "${asm}")
            file(WRITE ${bridge} "${asm}")
            add_subdirectory(${dobby_SOURCE_DIR} ${dobby_BINARY_DIR} EXCLUDE_FROM_ALL)
        endif()
        target_link_libraries(BloomCore PRIVATE dobby_static)
        target_include_directories(BloomCore PRIVATE ${dobby_SOURCE_DIR}/include)
        target_compile_definitions(BloomCore PRIVATE BLOOM_WITH_DOBBY)
    endif()
    target_link_libraries(BloomCore PRIVATE log)
    target_link_options(BloomCore PRIVATE "-Wl,-z,max-page-size=16384")
endif()

option(BLOOMCORE_TESTS "Build self-test" ON)
if(BLOOMCORE_TESTS)
    add_executable(bloom_test tests/test_main.cpp)
    target_compile_options(bloom_test PRIVATE -Wall -Wextra -Werror)
    target_link_libraries(bloom_test PRIVATE BloomCore ${CMAKE_DL_LIBS})
    enable_testing()
    add_test(NAME bloom_test COMMAND bloom_test)
endif()

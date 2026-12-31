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
    # Inline hooks are arm64 only. Dobby did not compile with the Android NDK.
    if(ANDROID_ABI STREQUAL "arm64-v8a")
        include(FetchContent)
        FetchContent_Declare(a64hook
            GIT_REPOSITORY https://github.com/Rprop/And64InlineHook
            GIT_TAG 2787585191552b291c508e7ae639557164441a13)
        FetchContent_MakeAvailable(a64hook)
        add_library(a64hook STATIC ${a64hook_SOURCE_DIR}/And64InlineHook.cpp)
        set_target_properties(a64hook PROPERTIES POSITION_INDEPENDENT_CODE ON)
        target_link_libraries(a64hook PRIVATE log)
        target_link_libraries(BloomCore PRIVATE a64hook)
        target_include_directories(BloomCore PRIVATE ${a64hook_SOURCE_DIR})
        target_compile_definitions(BloomCore PRIVATE BLOOM_WITH_HOOK)
        target_sources(BloomCore PRIVATE src/game_log_android.cpp)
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

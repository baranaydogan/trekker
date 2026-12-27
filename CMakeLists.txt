cmake_minimum_required(VERSION 3.15.0)

set(trekker_VERSION_MAJOR 1)
set(trekker_VERSION_MINOR 0)
set(trekker_VERSION_PATCH 0)

project(trekker VERSION ${trekker_VERSION_MAJOR}.${trekker_VERSION_MINOR}.${trekker_VERSION_PATCH} LANGUAGES CXX C)

set(CMDNAME trekker_v${trekker_VERSION})
message(STATUS ">> Building ${CMDNAME}")

set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install")

option(BUILD_SHARED_LIBS    "Build shared libraries"                        ON)
option(USE_SYSTEM_NIBRARY   "Use system nibrary if exists"                  OFF)
option(ENABLE_AUTOENCODER   "Enable autoencoder features. Requires Torch"   OFF)
option(ENABLE_CUDA          "Enable tracking on NVIDIA GPUs. Requires CUDA"  OFF)
option(BUILD_NATIVE         "Build with -march=native optimization"         ON)

# Using C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum OS X deployment version")

include_directories(${CMAKE_SOURCE_DIR}/src)
include_directories(${CMAKE_INCLUDE_PATH})
link_directories(${CMAKE_LIBRARY_PATH})

add_subdirectory(external)
include_directories(${NIBRARY_INCLUDE_DIR})
link_directories(${NIBRARY_LIBRARY_DIR})

message(STATUS ">> NIBRARY_LIBRARY_DIR: ${NIBRARY_LIBRARY_DIR}")
message(STATUS ">> NIBRARY_INCLUDE_DIR: ${NIBRARY_INCLUDE_DIR}")

# List source files
file(GLOB_RECURSE SRCS CONFIGURE_DEPENDS RELATIVE ${CMAKE_SOURCE_DIR} "src/*.c*")

list(REMOVE_ITEM SRCS "main.cpp")

# remove autoencoder files if not using ae
if(NOT ENABLE_AUTOENCODER)
    list(REMOVE_ITEM SRCS "src/cmd/autoencoder_cmd.cpp")
    list(REMOVE_ITEM SRCS "src/cmd/autoencoder_decode_predictor.cpp")
    list(REMOVE_ITEM SRCS "src/cmd/autoencoder_decode.cpp")
    list(REMOVE_ITEM SRCS "src/cmd/autoencoder_encode.cpp")
    list(REMOVE_ITEM SRCS "src/cmd/autoencoder_findClusterCenters.cpp")
    list(REMOVE_ITEM SRCS "src/cmd/autoencoder_finder.cpp")
    list(REMOVE_ITEM SRCS "src/cmd/autoencoder_matcher.cpp")
    list(REMOVE_ITEM SRCS "src/cmd/autoencoder_modelTest.cpp")
    list(REMOVE_ITEM SRCS "src/cmd/autoencoder_pairwise_compare.cpp")
endif()

# The page of the report command is built into the executable
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/report/report.html")
file(READ "src/report/report.html" REPORT_PAGE HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," REPORT_PAGE "${REPORT_PAGE}")
set(REPORT_PAGE_SRC "${CMAKE_BINARY_DIR}/reportPage.cpp")
file(WRITE "${REPORT_PAGE_SRC}.new" "extern const unsigned char REPORT_PAGE[];\nconst unsigned char REPORT_PAGE[] = {${REPORT_PAGE}0};\n")
configure_file("${REPORT_PAGE_SRC}.new" "${REPORT_PAGE_SRC}" COPYONLY) # Doesn't change the file if it is the same
list(APPEND SRCS "${REPORT_PAGE_SRC}")

# Set executable
add_executable(${CMDNAME} ${CMAKE_SOURCE_DIR}/src/main.cpp ${SRCS})

# Add version information
target_compile_definitions(${CMDNAME} PRIVATE
    TREKKER_VERSION_MAJOR=${trekker_VERSION_MAJOR}
    TREKKER_VERSION_MINOR=${trekker_VERSION_MINOR}
    TREKKER_VERSION_PATCH=${trekker_VERSION_PATCH}
)

find_package(OpenMP REQUIRED)

if(OpenMP_FOUND)
    target_compile_options(${CMDNAME} PUBLIC ${OpenMP_CXX_FLAGS})
    target_link_libraries(${CMDNAME} OpenMP::OpenMP_CXX)
    target_include_directories(${CMDNAME} PUBLIC ${OpenMP_CXX_INCLUDE_DIRS})
endif()

if(ENABLE_AUTOENCODER)
    find_package(Torch REQUIRED)
    target_link_libraries(${CMDNAME} ${TORCH_LIBRARIES})
    target_compile_definitions(${CMDNAME} PRIVATE ENABLE_AUTOENCODER)
endif()

if (ENABLE_MATPLOTLIB)
    find_package(Python3 COMPONENTS Interpreter Development QUIET)
    if (Python3_FOUND)
        target_link_libraries(${CMDNAME} Python3::Python)
        message(STATUS "Enabled matplotlib support. (Make sure your Python environment contains matplotlib.)")
        add_definitions(-D_HAS_MATPLOTLIB_)
    else()
        message(STATUS "Python3 not found. Disabling matplotlib support.")
    endif()
endif()

if ((CMAKE_CXX_COMPILER_ID MATCHES "GNU") OR (CMAKE_CXX_COMPILER_ID MATCHES "Clang") )
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++17")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -W -Wno-long-long -Wno-stringop-truncation -Wno-dev -Wno-unknown-pragmas -Wno-unused-result -Wall -Wextra -pedantic -pedantic-errors" CACHE STRING "C++ Compiler Flags" FORCE)
endif()

if ((CMAKE_CXX_COMPILER_ID MATCHES "GNU") AND (CMAKE_CXX_COMPILER_VERSION VERSION_LESS "9"))
    target_link_libraries(${CMDNAME} stdc++fs)
endif()

if (UNIX)

    # Architecture optimization
    if(BUILD_NATIVE)
        if(APPLE)
            target_compile_options(${CMDNAME} PRIVATE -mcpu=native)  # Apple Silicon (ARM) Clang
        else()
            target_compile_options(${CMDNAME} PRIVATE -march=native) # Standard Linux x86/ARM
        endif()
    else()
        target_compile_options(${CMDNAME} PRIVATE -mtune=generic)
    endif()
    
    # Thread support
    find_package(Threads)
    if(Threads_FOUND)
        target_link_libraries(${CMDNAME} Threads::Threads)
    else()
        message(WARNING "pthreads not found")
    endif()

    # Debug messages
    if(CMAKE_BUILD_TYPE MATCHES Debug)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=address")
    endif()

endif()

if (CMAKE_SYSTEM_NAME STREQUAL "Linux")

    message(STATUS ">> Trekker::Building for Linux")

elseif (CMAKE_SYSTEM_NAME STREQUAL "Darwin")

    message(STATUS ">> Trekker::Building for MacOs")
    add_compile_definitions(APPLE __APPLE__ MACH __MACH__)

elseif (CMAKE_SYSTEM_NAME STREQUAL "Windows")

    message(STATUS ">> Trekker::Building for Windows")

    # This must match the runtime library used by nibrary. libtorch requires the dynamic runtime (/MD).
    if (ENABLE_AUTOENCODER)
        set_target_properties(${CMDNAME} PROPERTIES MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

        # Windows looks for the libtorch DLLs next to the executable
        file(GLOB TORCH_DLLS "${TORCH_INSTALL_PREFIX}/lib/*.dll")
        install(FILES ${TORCH_DLLS} DESTINATION bin)
    else()
        set_target_properties(${CMDNAME} PROPERTIES MSVC_RUNTIME_LIBRARY "MultiThreaded")
    endif()

    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /std:c++17 /permissive- /bigobj")

    # For definitions
    add_compile_definitions(BUILD_FOR_WINDOWS _USE_MATH_DEFINES _WIN32 WIN32 _WIN64 WIN64)

    # Disable some compiler warnings
    set(DISABLED_WARNINGS "/wd4244 /wd4267 /wd4996 /wd4305 /wd4101 /wd4068 /wd4661 /wd4477 /wd4804 /wd4700")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${DISABLED_WARNINGS}")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${DISABLED_WARNINGS}")

    set_target_properties(${CMDNAME} PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS TRUE)

else()
    message(FATAL_ERROR ">> Trekker::This operating system is not supported")
endif()


if(BUILDING_NIBRARY_FROM_SOURCE)
    message(STATUS ">> NIBRARY_LIBRARY_DIR: ${NIBRARY_LIBRARY_DIR}")
    message(STATUS ">> NIBRARY_INCLUDE_DIR: ${NIBRARY_INCLUDE_DIR}")
    add_dependencies(${CMDNAME} build_nibrary)
endif()

target_link_libraries(${CMDNAME} ${NIBRARY_LIBRARIES})

if(ENABLE_CUDA)
    find_package(CUDAToolkit REQUIRED)
    target_link_libraries(${CMDNAME} CUDA::cudart_static) # Must come after nibrary
endif()

install(TARGETS ${CMDNAME} RUNTIME DESTINATION bin)

if(BUILDING_NIBRARY_FROM_SOURCE)
    install(DIRECTORY ${NIBRARY_INCLUDE_DIR} DESTINATION include)
endif()

add_custom_target(uninstall
    COMMAND ${CMAKE_COMMAND} -E echo "Uninstalling ${NIBRARY_LIBRARY_DIR}"
    COMMAND ${CMAKE_COMMAND} -E remove_directory -v "${NIBRARY_LIBRARY_DIR}"
    COMMAND ${CMAKE_COMMAND} -E echo "Uninstalling ${NIBRARY_INCLUDE_DIR}"
    COMMAND ${CMAKE_COMMAND} -E remove_directory -v "${NIBRARY_INCLUDE_DIR}"
    COMMAND ${CMAKE_COMMAND} -E echo "Uninstalling ${CMAKE_BINARY_DIR}/install/bin/${CMDNAME}"
    COMMAND ${CMAKE_COMMAND} -E remove -f "${CMAKE_BINARY_DIR}/install/bin/${CMDNAME}"
)


cmake_minimum_required (VERSION 3.10)

project(mcl
	VERSION 3.03
	LANGUAGES CXX C ASM)

if(NOT DEFINED CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE "Release")
endif()

set(MCL_FP_BIT 384 CACHE STRING "max bit size for Fp")
set(MCL_FR_BIT 256 CACHE STRING "max bit size for Fr")

option(
	MCL_STANDALONE
	"build without standard library"
	OFF
)

# TODO seems to have no effect. User needs to set when
# compiling/linking their code with the library
# Check there are no performance issues by removing this.
# It seemed like there was, but perhaps a coincidence...
option(
	MCL_USE_OMP
	"Use OMP for multi-threading support"
	ON
)

set(MCL_CFLAGS_STANDALONE -fno-threadsafe-statics -fno-exceptions -fno-rtti -DCYBOZU_DONT_USE_STRING -DCYBOZU_DONT_USE_EXCEPTION CACHE STRING "add user defined CFLAGS")

# TODO probably ok to remove, as it's hard coded to TRUE below
option(
	MCL_USE_LLVM
	"use base64.ll with -DCMAKE_CXX_COMPILER=clang++"
	ON
)

# TODO get these working
option(
	MCL_BUILD_SAMPLE
	"Build mcl samples"
	OFF
)

# TODO check this still works
option(
	MCL_BUILD_TESTING
	"Build mcl tests"
	OFF
)

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
	set(BIT "64")
else()
	set(BIT "32")
endif()

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_CURRENT_SOURCE_DIR}/cmake")


set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Ensure output directories exist (useful for custom commands)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# For other platforms, create targets with normal sources
add_library(mcl SHARED src/fp.cpp)
add_library(mcl_st STATIC src/fp.cpp)
add_library(mcl::mcl ALIAS mcl)
target_include_directories(mcl PUBLIC
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
	$<INSTALL_INTERFACE:$CMAKE_INSTALL_DIR/include>)
set_target_properties(mcl PROPERTIES
	POSITION_INDEPENDENT_CODE ON)
set_target_properties(mcl PROPERTIES
	OUTPUT_NAME mcl
	VERSION ${mcl_VERSION}
	SOVERSION ${mcl_VERSION_MAJOR})

add_library(mcl::mcl_st ALIAS mcl_st)
target_include_directories(mcl_st PUBLIC
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
	$<INSTALL_INTERFACE:$CMAKE_INSTALL_DIR/include>)
set_target_properties(mcl_st PROPERTIES
	OUTPUT_NAME mcl
	POSITION_INDEPENDENT_CODE ON)

target_compile_definitions(mcl PUBLIC MCL_FP_BIT=${MCL_FP_BIT} MCL_FR_BIT=${MCL_FR_BIT})
target_compile_definitions(mcl_st PUBLIC MCL_FP_BIT=${MCL_FP_BIT} MCL_FR_BIT=${MCL_FR_BIT})

# Set compiler flags for warnings
	# NOTE -DNDEBUG & -O3 get added automatically from CMAKE_BUILD_TYPE=Release
	# -fPIC gets added from POSITION_INDEPENDENT_CODE ON
set(MCL_COMPILE_OPTIONS -Wall -Wextra -Wpedantic -Wformat=2 -Wcast-qual -Wcast-align
	-Wwrite-strings -Wfloat-equal -Wpointer-arith -march=znver3 -Ofast -flto -fomit-frame-pointer -fstrict-aliasing)

if (${MCL_STANDALONE})
	list(APPEND MCL_COMPILE_OPTIONS ${MCL_CFLAGS_STANDALONE})
endif()

if(MCL_COMPILE_OPTIONS)
	target_compile_options(mcl PRIVATE ${MCL_COMPILE_OPTIONS})
	target_compile_options(mcl_st PRIVATE ${MCL_COMPILE_OPTIONS})
endif()

# use bint-x64 on x64, bint${BIT}.ll on the other CPU
target_sources(mcl PRIVATE src/asm/bint-x64-amd64.S)
target_sources(mcl_st PRIVATE src/asm/bint-x64-amd64.S)

# use generated asm or compile base${BIT}.ll by clang
# TODO see if error with MCL_USE_LLVM=0
# TODO is clang actually being used?
# TODO any performance issues or bugs with just gcc?
target_compile_definitions(mcl PUBLIC MCL_USE_LLVM=1)
target_compile_definitions(mcl_st PUBLIC MCL_USE_LLVM=1)
target_sources(mcl PRIVATE src/asm/x86-64.S)
target_sources(mcl_st PRIVATE src/asm/x86-64.S)

# use src/msm_avx.cpp on x64
set(MSM_OBJ "${CMAKE_CURRENT_BINARY_DIR}/msm_avx.o")

add_custom_command(OUTPUT ${MSM_OBJ}
	COMMAND ${CMAKE_CXX_COMPILER} -c -o ${MSM_OBJ} ${CMAKE_CURRENT_SOURCE_DIR}/src/msm_avx.cpp ${MCL_COMPILE_OPTIONS} -I ${CMAKE_CURRENT_SOURCE_DIR}/include -mavx512f -mavx512ifma -std=c++11 -fno-rtti -DCYBOZU_DONT_USE_STRING -DCYBOZU_DONT_USE_EXCEPTION
	WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
add_custom_target(msm_avx.o
	SOURCES ${MSM_OBJ})
target_link_libraries(mcl PUBLIC ${MSM_OBJ})
add_dependencies(mcl msm_avx.o)
target_sources(mcl_st PRIVATE ${MSM_OBJ})

install(TARGETS mcl mcl_st
	EXPORT mclTargets
	LIBRARY DESTINATION lib
	ARCHIVE DESTINATION lib
	RUNTIME DESTINATION lib)

install(DIRECTORY include/mcl
	DESTINATION include
	FILES_MATCHING PATTERN "*.hpp"
	PATTERN "curve_type.h"
	PATTERN "bn.h"
	PATTERN "bn_c256.h"
	PATTERN "bn_c384_256.h"
	PATTERN "bn_c384.h")
install(DIRECTORY include/cybozu
	DESTINATION include
	FILES_MATCHING PATTERN "*.hpp")

install(EXPORT mclTargets
	FILE mclTargets.cmake
	NAMESPACE mcl::
	DESTINATION lib/cmake/mcl)

# support local build-tree export to allow import from external projects
export(EXPORT mclTargets
	FILE mclTargets.cmake
	NAMESPACE mcl::)
set(CMAKE_EXPORT_PACKAGE_REGISTRY ON)
export(PACKAGE mcl)

# Tests
if(MCL_BUILD_TESTING)
	enable_testing()
	add_subdirectory(test)
endif()

if(MCL_BUILD_SAMPLE)
	# sample code
	add_subdirectory(sample)
endif()

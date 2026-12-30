cmake_minimum_required(VERSION 3.25)

if(CMAKE_C_COMPILER_TARGET AND NOT CMAKE_ASM_COMPILER_TARGET)
	set(CMAKE_ASM_COMPILER_TARGET "${CMAKE_C_COMPILER_TARGET}")
endif()

project(Platform LANGUAGES C ASM)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_C_STANDARD_LIBRARIES "")
set(CMAKE_C_VISIBILITY_PRESET hidden)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_SHARED_LIBRARY_PREFIX "")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(CMAKE_COLOR_DIAGNOSTICS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Doxygen)
set(DOXYGEN_OPTIMIZE_OUTPUT_FOR_C YES)
set(DOXYGEN_EXTRACT_ALL NO)
set(DOXYGEN_ENABLE_PREPROCESSING YES)
set(DOXYGEN_MACRO_EXPANSION YES)
set(DOXYGEN_EXPAND_ONLY_PREDEF YES)
set(DOXYGEN_GENERATE_LATEX NO)
set(DOXYGEN_GENERATE_TREEVIEW YES)
set(DOXYGEN_FULL_PATH_NAMES YES)
set(DOXYGEN_STRIP_FROM_PATH "${CMAKE_SOURCE_DIR}")
set(DOXYGEN_USE_MDFILE_AS_MAINPAGE "${CMAKE_SOURCE_DIR}/README.md")
set(DOXYGEN_PREDEFINED
	"_DEBUG"
	"constructor="
	"deprecated(...)=[[deprecated(__VA_ARGS__)]]"
	"destructor="
	"exported="
	"nodiscard(...)=[[nodiscard(__VA_ARGS__)]]"
	"noreturn=[[noreturn]]"
	"section(...)="
	"pure=[[pure]]"
	"unused=[[maybe_unused]]"
)

option(USE_LOADER "Use custom dynamic loader" OFF)
option(SAVE_TEMPS "Keep intermediate files and dumps" ON)

# FUTURE: Separate test runner executable
option(INCLUDE_TESTS "Include tests in the built objects" ON)

if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")
	set(ARCH "x64")
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$")
	set(ARCH "arm64")
else()
	message(FATAL_ERROR "Unsupported architecture ${CMAKE_SYSTEM_PROCESSOR}")
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
	set(OS "linux")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
	set(OS "windows")
else()
	message(FATAL_ERROR "Unsupported OS ${CMAKE_SYSTEM_NAME}")
endif()

get_filename_component(COMPILER_DIR "${CMAKE_C_COMPILER}" DIRECTORY)
find_program(OBJDUMP NAMES llvm-objdump objdump HINTS "${COMPILER_DIR}")
find_program(READELF NAMES llvm-readelf readelf HINTS "${COMPILER_DIR}")

add_library(module INTERFACE)

target_compile_definitions(module INTERFACE
	$<$<PLATFORM_ID:Linux>:_LINUX>
	$<$<PLATFORM_ID:Windows>:_WINDOWS>
	$<$<STREQUAL:${ARCH},x64>:X64>
	$<$<STREQUAL:${ARCH},arm64>:ARM64>
	$<$<CONFIG:Debug>:_DEBUG>
)

target_compile_options(module INTERFACE
	-nostdinc
	$<$<CONFIG:Release>:-flto>
	$<$<COMPILE_LANGUAGE:C>:
		-ffreestanding -fvisibility=hidden -fdefer-ts
		-Wall -Wextra -Wshadow -Winvalid-pch -Wnullable-to-nonnull-conversion
		-ffast-math -funsigned-char -masm=intel
		$<$<CONFIG:Debug>:
			-O0 -g -Werror
			$<$<BOOL:${SAVE_TEMPS}>:
				-save-temps=obj -fverbose-asm
				$<$<C_COMPILER_ID:Clang>:-Xclang -gsrc-hash=none>
			>
		>
	>
)

target_link_options(module INTERFACE
	-nostdlib
	$<$<CONFIG:Release>:-flto>
	$<$<C_COMPILER_ID:Clang>:-fuse-ld=lld>
	$<$<STREQUAL:${OS},linux>:-Wl,-rpath,$ORIGIN>
)

set_target_properties(module PROPERTIES
	PREFIX ""
	POSITION_INDEPENDENT_CODE ON
	LINKER_LANGUAGE C
	DEFINE_SYMBOL ""
)

set(SOURCE_ROOTS)
foreach(DIR "${CMAKE_SOURCE_DIR}/Platform/src" "${CMAKE_SOURCE_DIR}/src")
	if(IS_DIRECTORY "${DIR}")
		if(IS_DIRECTORY "${DIR}/platform")
			set(PLATFORM_DIR "${DIR}")
		endif()
		list(APPEND SOURCE_ROOTS "${DIR}")
	endif()
endforeach()

set(INCLUDE_DIRS)
set(MODULE_DIRS)
foreach(ROOT IN LISTS SOURCE_ROOTS)
	file(GLOB CHILDREN LIST_DIRECTORIES true "${ROOT}/*")
	foreach(DIR IN LISTS CHILDREN)
		if(IS_DIRECTORY "${DIR}")
			get_filename_component(NAME "${DIR}" NAME)
			list(APPEND MODULE_DIRS "${DIR}")
			if(IS_DIRECTORY "${DIR}/include")
				list(APPEND INCLUDE_DIRS "${DIR}/include")
				target_include_directories(module SYSTEM INTERFACE "${DIR}/include")
			endif()
		endif()
	endforeach()
endforeach()

if(Doxygen_FOUND)
	doxygen_add_docs(docs "${CMAKE_SOURCE_DIR}/README.md" ${INCLUDE_DIRS})
endif()

foreach(DIR IN LISTS MODULE_DIRS)
	get_filename_component(NAME "${DIR}" NAME)

	if(NAME STREQUAL "loader" AND NOT USE_LOADER)
		continue()
	endif()

	file(GLOB_RECURSE SRCS CONFIGURE_DEPENDS "${DIR}/*.c")
	file(GLOB_RECURSE ASM_SRCS CONFIGURE_DEPENDS "${DIR}/*.${ARCH}.S")
	file(GLOB_RECURSE SPEC_SRCS CONFIGURE_DEPENDS "${DIR}/*.spec.c")

	foreach(DISABLED_OS IN ITEMS linux windows)
		if(NOT DISABLED_OS STREQUAL OS)
			list(FILTER SRCS EXCLUDE REGEX "/${DISABLED_OS}/")
			list(FILTER ASM_SRCS EXCLUDE REGEX "/${DISABLED_OS}/")
			list(FILTER SPEC_SRCS EXCLUDE REGEX "/${DISABLED_OS}/")
		endif()
	endforeach()

	if(SPEC_SRCS AND INCLUDE_TESTS)
		list(APPEND SRCS "${PLATFORM_DIR}/test.c")
	else()
		list(REMOVE_ITEM SRCS ${SPEC_SRCS} "${PLATFORM_DIR}/test.c")
	endif()

	if(NOT SRCS AND NOT ASM_SRCS)
		continue()
	endif()

	if(EXISTS "${DIR}/executable.cmake")
		add_executable(${NAME} ${SRCS} ${ASM_SRCS})
		target_link_options(${NAME} PRIVATE
			$<$<STREQUAL:${OS},linux>:-Wl,-e,Entry,--export-dynamic>
			$<$<STREQUAL:${OS},windows>:-Wl,/entry:Entry,/subsystem:console>
		)
		if(NOT USE_LOADER AND UNIX)
			target_link_libraries(${NAME} PRIVATE c)
		endif()
	elseif(EXISTS "${DIR}/static.cmake")
		add_library(${NAME} STATIC ${SRCS} ${ASM_SRCS})
	elseif(EXISTS "${DIR}/shared.cmake")
		add_library(${NAME} SHARED ${SRCS} ${ASM_SRCS})
		target_link_options(${NAME} PRIVATE
			$<$<STREQUAL:${OS},linux>:-Bsymbolic-functions>
		)
	elseif(EXISTS "${DIR}/module.cmake")
		add_library(${NAME} MODULE ${SRCS} ${ASM_SRCS})
	else()
		continue()
	endif()

	set_source_files_properties(${ASM_SRCS} PROPERTIES COMPILE_OPTIONS "-x;assembler-with-cpp")
	target_link_libraries(${NAME} PRIVATE module)
	target_compile_definitions(${NAME} PRIVATE MODULE="${DIR}")
	
	if(SPEC_SRCS)
		add_library(${NAME}.spec STATIC ${SPEC_SRCS})
		target_link_libraries(${NAME}.spec PRIVATE module)
		target_link_libraries(${NAME}.spec PRIVATE ${NAME})
		target_compile_definitions(${NAME}.spec PRIVATE MODULE="${DIR}")
	endif()

	if(SAVE_TEMPS AND UNIX)
		if(OBJDUMP)
			add_custom_command(TARGET ${NAME} POST_BUILD
				COMMAND "${OBJDUMP}" -S -M intel $<TARGET_FILE:${NAME}> > $<TARGET_FILE:${NAME}>.dump.asm
			)
		endif()
		if(READELF)
			add_custom_command(TARGET ${NAME} POST_BUILD
				COMMAND "${READELF}" -a $<TARGET_FILE:${NAME}> > $<TARGET_FILE:${NAME}>.dump.dat
			)
		endif()
	endif()
endforeach()

foreach(DIR IN LISTS MODULE_DIRS)
	get_filename_component(NAME "${DIR}" NAME)
	if(TARGET ${NAME})
		file(GLOB IMPORTS CONFIGURE_DEPENDS "${DIR}/*.cmake")
		foreach(IMPORT IN LISTS IMPORTS)
			include("${IMPORT}")
		endforeach()
	endif()
endforeach()

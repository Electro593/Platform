cmake_minimum_required(VERSION 4.5.1)
project(Platform LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_C_VISIBILITY_PRESET hidden)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_SHARED_LIBRARY_PREFIX "")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(CMAKE_COLOR_DIAGNOSTICS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(USE_LOADER "Use custom dynamic loader" OFF)
option(SAVE_TEMPS "Keep intermediate files and dumps" ON)

add_library(module INTERFACE)

target_compile_definitions(module INTERFACE
	_WORD_SIZE=64
	$<$<PLATFORM_ID:Linux>:_LINUX>
	$<$<PLATFORM_ID:Windows>:_WIN32>
	$<$<STREQUAL:${CMAKE_SYSTEM_PROCESSOR},x86_64>:_X64>
	$<$<CONFIG:Debug>:_DEBUG>
)

target_compile_options(module INTERFACE
	-nostdinc -ffreestanding -fvisibility=hidden
	-Wall -Wextra -Werror -Wshadow -Winvalid-pch
	-ffast-math -funsigned-char -masm=intel
	-fno-stack-check -fno-stack-protector -mno-stack-arg-probe
	-Wno-error=cast-function-type
	-Wno-error=comment
	-Wno-error=sign-compare
	-Wno-error=missing-braces
	-Wno-error=unused-function
	-Wno-error=unused-variable
	-Wno-error=unused-parameter
	-Wno-error=unused-but-set-parameter
	-Wno-error=unused-but-set-variable
	-include${CMAKE_SOURCE_DIR}/Platform/src/shared.h
	$<$<BOOL:${SAVE_TEMPS}>:-save-temps=obj -fverbose-asm>
	$<$<AND:$<C_COMPILER_ID:Clang>,$<BOOL:${SAVE_TEMPS}>,$<CONFIG:Debug>>:-Xclang -gsrc-hash=none>
	$<$<CONFIG:Release>:-flto>
)

target_link_options(module INTERFACE
	-nostdlib
	$<$<CONFIG:Release>:-flto>
	$<$<C_COMPILER_ID:Clang>:-fuse-ld=lld>
)

set(SOURCE_ROOTS)
# foreach(DIR "${CMAKE_SOURCE_DIR}/Platform/src" "${CMAKE_SOURCE_DIR}/src")
foreach(DIR "${CMAKE_SOURCE_DIR}/Platform/src")
	if(IS_DIRECTORY "${DIR}")
		list(APPEND SOURCE_ROOTS "${DIR}")
	endif()
endforeach()

set(MODULE_DIRS)
foreach(ROOT IN LISTS SOURCE_ROOTS)
	target_include_directories(module SYSTEM INTERFACE "${ROOT}")
	file(GLOB CHILDREN LIST_DIRECTORIES true "${ROOT}/*")
	foreach(DIR IN LISTS CHILDREN)
		if(IS_DIRECTORY "${DIR}")
			list(APPEND MODULE_DIRS "${DIR}")
			if(IS_DIRECTORY "${DIR}/include")
				target_include_directories(module SYSTEM INTERFACE "${DIR}/include")
			endif()
		endif()
	endforeach()
endforeach()

foreach(DIR IN LISTS MODULE_DIRS)
	get_filename_component(NAME "${DIR}" NAME)
	string(TOUPPER "${NAME}" UPPER_NAME)

	if(NAME STREQUAL "template" OR (NAME STREQUAL "loader" AND NOT USE_LOADER))
		continue()
	endif()

	if(NAME STREQUAL "platform")
		set(OS_DIR "$<IF:$<PLATFORM_ID:Windows>,win32,linux>")
		add_executable(${NAME} "${DIR}/${OS_DIR}/entry.c")
		target_link_options(${NAME} PRIVATE -ePlatform_Entry -Wl,-rpath,.)
		if(NOT USE_LOADER AND UNIX)
			target_link_libraries(${NAME} PRIVATE c)
		endif()
	else()
		if(IS_DIRECTORY "${DIR}/include")
			FILE(GLOB_RECURSE SRCS CONFIGURE_DEPENDS "${DIR}/*.c")
		else()
			set(SRCS "${DIR}/main.c")
		endif()
		add_library(${NAME} SHARED ${SRCS})
		set_target_properties(${NAME} PROPERTIES
			PREFIX ""
			POSITION_INDEPENDENT_CODE ON
		)
		target_link_options(${NAME} PRIVATE
			-Wl,-Bsymbolic,-rpath,.
			-Wl,-soname,$<TARGET_FILE_NAME:${NAME}>
		)
		if(NAME STREQUAL "loader")
			target_link_options(${NAME} PRIVATE -eLoader_Entry -Wl,-z,now)
		endif()
	endif()

	if(EXISTS "${DIR}/pch.h")
		target_precompile_headers(${NAME} PRIVATE "${DIR}/pch.h")
	endif()

	target_link_libraries(${NAME} PRIVATE module)
	target_compile_definitions(${NAME} PRIVATE
		_MODULE_NAME=${NAME}
		_${UPPER_NAME}_MODULE
	)

	if(SAVE_TEMPS AND UNIX)
		add_custom_command(TARGET ${NAME} POST_BUILD
			COMMAND objdump --source-comment -M intel $<TARGET_FILE:${NAME}> > $<TARGET_FILE:${NAME}>.dump.asm
			COMMAND readelf -a -x .data -x .got.plt $<TARGET_FILE:${NAME}> > $<TARGET_FILE:${NAME}>.dump.dat
		)
	endif()
endforeach()

foreach(DIR IN LISTS MODULE_DIRS)
	if(EXISTS "${DIR}/module.cmake")
		include("${DIR}/module.cmake")
	endif()
endforeach()

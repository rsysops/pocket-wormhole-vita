cmake_minimum_required(VERSION 3.10...3.28)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
	message(FATAL_ERROR "Build with ./build.sh (Docker), or pass -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake")
endif()

project(pocketwormhole CXX)

# The app's version, the one the Vita shows: ## dot ## (vita_create_vpk
# refuses anything else). Change it here only.
set(GAME_VERSION "00.01")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The log's version: the app's, and the commit it was built from, "-dirty"
# with changes not committed
set(GAME_VERSION_BUILD "")
find_package(Git)
if(GIT_FOUND)
	execute_process(COMMAND ${GIT_EXECUTABLE} describe --always --dirty
		WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
		OUTPUT_VARIABLE git_describe_out
		OUTPUT_STRIP_TRAILING_WHITESPACE
		ERROR_QUIET
		RESULT_VARIABLE git_describe_result)
	if(git_describe_result EQUAL 0 AND git_describe_out MATCHES "([0-9a-f]+)(-dirty)?$")
		set(GAME_VERSION_BUILD " (${CMAKE_MATCH_1}${CMAKE_MATCH_2})")
	endif()
endif()
message(STATUS "Version is ${GAME_VERSION}${GAME_VERSION_BUILD}")
configure_file("${CMAKE_SOURCE_DIR}/src/vita/version.h.in"
	"${CMAKE_BINARY_DIR}/generated/version.h")

add_compile_options(-Wall -Wextra -O2 -g -mcpu=cortex-a9 -mfpu=neon)

# pugixml (third_party/pugixml), as it comes
add_library(pugixml STATIC third_party/pugixml/pugixml.cpp)
target_include_directories(pugixml PUBLIC third_party/pugixml)

# The engine's port (src/engine): portable C++, also built on the PC by tests/
add_library(engine STATIC
	src/engine/Datafile.cpp
	src/engine/game/MainGame.cpp
	src/engine/sys/PlatformSpecific.cpp)
target_include_directories(engine PUBLIC src)
target_link_libraries(engine PUBLIC pugixml)

add_executable(pocketwormhole src/vita/main.cpp)
target_include_directories(pocketwormhole PRIVATE ${CMAKE_BINARY_DIR}/generated)
target_link_libraries(pocketwormhole
	engine
	vitaGL vitashark SceShaccCgExt taihen_stub SceShaccCg_stub mathneon
	SceKernelDmacMgr_stub SceGxm_stub SceDisplay_stub SceCtrl_stub SceTouch_stub
	SceCommonDialog_stub SceAppMgr_stub SceAppUtil_stub SceSysmodule_stub
	SceIofilemgr_stub SceRtc_stub
	m)

include("${CMAKE_SOURCE_DIR}/vita/vita.cmake")

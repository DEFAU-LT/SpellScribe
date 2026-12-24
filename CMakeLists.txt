cmake_minimum_required(VERSION 3.21)

project(SpellScribe VERSION 2.0.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

configure_file(cmake/Version.h.in "${CMAKE_CURRENT_BINARY_DIR}/include/Version.h" @ONLY)
configure_file(cmake/version.rc.in "${CMAKE_CURRENT_BINARY_DIR}/version.rc" @ONLY)

#---------------------------------------------------------
# Deployment target (optional)
#   SKYRIM_MODS_FOLDER = MO2 "mods" folder  -> <folder>/<ProjectName>/SKSE/Plugins
#   SKYRIM_FOLDER      = game folder        -> <folder>/Data/SKSE/Plugins
#---------------------------------------------------------
if(DEFINED ENV{SKYRIM_MODS_FOLDER} AND IS_DIRECTORY "$ENV{SKYRIM_MODS_FOLDER}")
    set(OUTPUT_FOLDER "$ENV{SKYRIM_MODS_FOLDER}/${PROJECT_NAME}")
elseif(DEFINED ENV{SKYRIM_FOLDER} AND IS_DIRECTORY "$ENV{SKYRIM_FOLDER}/Data")
    set(OUTPUT_FOLDER "$ENV{SKYRIM_FOLDER}/Data")
endif()

#---------------------------------------------------------
# CommonLibSSE-NG, shared between mods (Repos/Shared/CommonLibSSE-NG), same setup as
# Dynamic Book Framework: Release links the prebuilt bundle, Debug builds from source.
#---------------------------------------------------------
set(COMMONLIB_SSE_FOLDER "$ENV{COMMONLIB_SSE_FOLDER}" CACHE PATH "CommonLibSSE-NG source folder")
if(NOT COMMONLIB_SSE_FOLDER)
    set(COMMONLIB_SSE_FOLDER "${CMAKE_CURRENT_SOURCE_DIR}/../Shared/CommonLibSSE-NG" CACHE PATH "" FORCE)
endif()
if(NOT EXISTS "${COMMONLIB_SSE_FOLDER}/CMakeLists.txt")
    message(FATAL_ERROR "CommonLibSSE-NG not found at ${COMMONLIB_SSE_FOLDER}")
endif()
message(STATUS "CommonLibSSE-NG: ${COMMONLIB_SSE_FOLDER}")
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("${COMMONLIB_SSE_FOLDER}" "${CMAKE_CURRENT_BINARY_DIR}/CommonLibSSE-NG" EXCLUDE_FROM_ALL)
include("${COMMONLIB_SSE_FOLDER}/cmake/CommonLibSSE.cmake")

#---------------------------------------------------------
# Transcription Framework's public API header (SpellScribe's puzzles run on it).
# Only the header is used: the DLLs talk through SKSE messaging.
#---------------------------------------------------------
set(TRF_FOLDER "${CMAKE_CURRENT_SOURCE_DIR}/../TranscriptionFramework" CACHE PATH "Transcription Framework repo (for its API header)")
if(NOT EXISTS "${TRF_FOLDER}/include/TranscriptionFrameworkAPI.h")
    message(FATAL_ERROR "TranscriptionFrameworkAPI.h not found in ${TRF_FOLDER}/include")
endif()
set(DBF_FOLDER "${CMAKE_CURRENT_SOURCE_DIR}/../NewMod" CACHE PATH "Dynamic Book Framework repo (for its API header: the codex note)")
if(NOT EXISTS "${DBF_FOLDER}/include/DynamicBookFrameworkAPI.h")
    message(FATAL_ERROR "DynamicBookFrameworkAPI.h not found in ${DBF_FOLDER}/include")
endif()

#---------------------------------------------------------
# Core: pure C++ (no CommonLib, no Windows). Incantation generator, Description Framework ini lines.
#---------------------------------------------------------
file(GLOB CORE_SOURCES CONFIGURE_DEPENDS "src/core/*.cpp" "src/core/*.h")
add_library(SSCore STATIC ${CORE_SOURCES})
target_include_directories(SSCore PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(SSCore PUBLIC cxx_std_23)

option(SS_TESTS "Build the core unit tests" ON)
if(SS_TESTS)
    file(GLOB TEST_SOURCES CONFIGURE_DEPENDS "tests/*.cpp" "tests/*.h")
    add_executable(SSTests ${TEST_SOURCES})
    target_link_libraries(SSTests PRIVATE SSCore)
endif()

#---------------------------------------------------------
# Plugin
#---------------------------------------------------------
file(GLOB PLUGIN_SOURCES CONFIGURE_DEPENDS "src/*.cpp" "src/engine/*.cpp" "src/api/*.cpp" "src/features/*.cpp")
file(GLOB PLUGIN_HEADERS CONFIGURE_DEPENDS "include/*.h" "src/engine/*.h" "src/api/*.h" "src/features/*.h")

add_commonlibsse_plugin(${PROJECT_NAME}
    AUTHOR "DEFAU-LT"
    SOURCES ${PLUGIN_SOURCES} ${PLUGIN_HEADERS} "${CMAKE_CURRENT_BINARY_DIR}/version.rc"
)

target_include_directories(${PROJECT_NAME}
    PRIVATE
        "${PROJECT_SOURCE_DIR}/include"
        "${PROJECT_SOURCE_DIR}/src"
        "${TRF_FOLDER}/include"
        "${DBF_FOLDER}/include"
        "${CMAKE_CURRENT_BINARY_DIR}/include"
)
target_link_libraries(${PROJECT_NAME} PRIVATE SSCore)
target_precompile_headers(${PROJECT_NAME} PRIVATE "include/PCH.h")

#---------------------------------------------------------
# Post-build copy
#---------------------------------------------------------
if(DEFINED OUTPUT_FOLDER)
    set(DLL_FOLDER "${OUTPUT_FOLDER}/SKSE/Plugins")
    message(STATUS "SKSE plugin output folder: ${DLL_FOLDER}")
    add_custom_command(
        TARGET "${PROJECT_NAME}" POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${DLL_FOLDER}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:${PROJECT_NAME}>" "${DLL_FOLDER}/$<TARGET_FILE_NAME:${PROJECT_NAME}>"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_PDB_FILE:${PROJECT_NAME}>" "${DLL_FOLDER}/$<TARGET_PDB_FILE_NAME:${PROJECT_NAME}>"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/dist" "${OUTPUT_FOLDER}"
        VERBATIM
    )
endif()

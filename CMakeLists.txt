cmake_minimum_required(VERSION 3.15)
project(msdfgen-c VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(CTest)

set(FT_DISABLE_ZLIB ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BZIP2 ON CACHE BOOL "" FORCE)
set(FT_DISABLE_PNG ON CACHE BOOL "" FORCE)
set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BROTLI ON CACHE BOOL "" FORCE)
FetchContent_Declare(freetype
    GIT_REPOSITORY https://github.com/freetype/freetype.git
    GIT_TAG VER-2-13-3
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(freetype)
add_library(Freetype::Freetype INTERFACE IMPORTED)
set_target_properties(Freetype::Freetype PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "$<TARGET_PROPERTY:freetype,INTERFACE_INCLUDE_DIRECTORIES>"
    INTERFACE_LINK_LIBRARIES "$<TARGET_LINKER_FILE:freetype>")

set(MSDFGEN_BUILD_STANDALONE OFF CACHE BOOL "" FORCE)
set(MSDFGEN_CORE_ONLY OFF CACHE BOOL "" FORCE)
set(MSDFGEN_USE_VCPKG OFF CACHE BOOL "" FORCE)
set(MSDFGEN_USE_SKIA OFF CACHE BOOL "" FORCE)
set(MSDFGEN_DISABLE_SVG ON CACHE BOOL "" FORCE)
set(MSDFGEN_DISABLE_PNG ON CACHE BOOL "" FORCE)
set(MSDFGEN_INSTALL ON CACHE BOOL "" FORCE)
set(MSDFGEN_INSTALL_NO_GLOBAL_INCLUDE ON CACHE BOOL "" FORCE)
set(MSDFGEN_DYNAMIC_RUNTIME ON CACHE BOOL "" FORCE)

FetchContent_Declare(msdfgen
    GIT_REPOSITORY https://github.com/Chlumsky/msdfgen.git
    GIT_TAG v1.13.1
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(msdfgen)
add_dependencies(msdfgen-ext freetype)
if(MINGW AND BUILD_SHARED_LIBS)
    target_link_options(msdfgen-core PRIVATE -Wl,--export-all-symbols)
    target_link_options(msdfgen-ext PRIVATE -Wl,--export-all-symbols)
endif()

add_library(msdfgen-c src/msdfgen-c.cpp)
add_library(msdfgen-c::msdfgen-c ALIAS msdfgen-c)
target_compile_features(msdfgen-c PRIVATE cxx_std_11)
target_include_directories(msdfgen-c PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(msdfgen-c PRIVATE msdfgen::msdfgen)
if(BUILD_SHARED_LIBS)
    target_compile_definitions(msdfgen-c PRIVATE MSDFGEN_C_BUILD_SHARED INTERFACE MSDFGEN_C_SHARED)
endif()

install(TARGETS msdfgen-c EXPORT msdfgen-cTargets
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES include/msdfgen-c.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES LICENSE THIRD_PARTY_NOTICES.md DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/msdfgen-c)
install(FILES "${msdfgen_SOURCE_DIR}/LICENSE.txt" DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/msdfgen-c/msdfgen)
install(FILES "${freetype_SOURCE_DIR}/LICENSE.TXT" DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/msdfgen-c/freetype)
install(FILES "${freetype_SOURCE_DIR}/docs/FTL.TXT" "${freetype_SOURCE_DIR}/docs/GPLv2.TXT"
    DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/msdfgen-c/freetype/docs)
install(FILES "${freetype_SOURCE_DIR}/src/bdf/README" DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/msdfgen-c/freetype/src/bdf)
install(FILES "${freetype_SOURCE_DIR}/src/pcf/README" DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/msdfgen-c/freetype/src/pcf)
install(FILES "${freetype_SOURCE_DIR}/src/gzip/zlib.h" DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/msdfgen-c/freetype/src/gzip)
install(EXPORT msdfgen-cTargets NAMESPACE msdfgen-c::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/msdfgen-c)
configure_package_config_file(cmake/msdfgen-cConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/msdfgen-cConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/msdfgen-c)
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/msdfgen-cConfigVersion.cmake
    VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/msdfgen-cConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/msdfgen-cConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/msdfgen-c)

if(BUILD_TESTING)
    add_executable(msdfgen-c-test tests/test.c)
    set_target_properties(msdfgen-c-test PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
    target_link_libraries(msdfgen-c-test PRIVATE msdfgen-c)
    if(WIN32 AND BUILD_SHARED_LIBS)
        add_custom_command(TARGET msdfgen-c-test POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:msdfgen-core> $<TARGET_FILE:msdfgen-ext> $<TARGET_FILE:freetype>
                $<TARGET_FILE_DIR:msdfgen-c-test>)
    endif()
    add_test(NAME msdfgen-c-test COMMAND msdfgen-c-test
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/abeezee/ABeeZee-Regular.ttf")
endif()

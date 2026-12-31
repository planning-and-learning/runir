cmake_minimum_required(VERSION 3.21)

# brokkr (pybrokkr): build helpers, found as every dependency is: its prefix asked of the configuring Python (the
# venv's, -DPython_EXECUTABLE; scikit-build-core sets it in wheel builds), put on CMAKE_PREFIX_PATH, nowhere else searched.
if(NOT Python_EXECUTABLE)
    message(FATAL_ERROR "brokkr: no Python_EXECUTABLE: configure with -DPython_EXECUTABLE=<venv>/bin/python of a venv that has pybrokkr.")
endif()
execute_process(COMMAND "${Python_EXECUTABLE}" -m pybrokkr --cmake-dir
                OUTPUT_VARIABLE _brokkr_dir OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE _brokkr_result)
if(NOT _brokkr_result EQUAL 0)
    message(FATAL_ERROR "brokkr: ${Python_EXECUTABLE} has no pybrokkr: configure with -DPython_EXECUTABLE=<venv>/bin/python of a venv that has it.")
endif()
cmake_path(GET _brokkr_dir PARENT_PATH _brokkr_prefix)
list(PREPEND CMAKE_PREFIX_PATH "${_brokkr_prefix}")
find_package(brokkr CONFIG REQUIRED PATHS ${CMAKE_PREFIX_PATH} NO_DEFAULT_PATH)
brokkr_read_project_version(RUNIR_PROJECT_VERSION "${CMAKE_CURRENT_SOURCE_DIR}/pyproject.toml")

project(runir VERSION "${RUNIR_PROJECT_VERSION}" LANGUAGES CXX)

# Project configuration

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)

# Options

option(RUNIR_USE_LLD "Use LLVM lld with Clang when available." ON)
option(RUNIR_ENABLE_LTO "Enable link-time optimization for Release builds." ON)
option(
    RUNIR_HEADER_INSTANTIATION
    "Instantiate templates in in-tree translation units at higher compile time cost."
    OFF
)
option(RUNIR_BUILD_PYRUNIR "Build pyrunir Python bindings." OFF)
option(RUNIR_BUILD_TESTS "Build Runir tests." OFF)
option(RUNIR_BUILD_EXECUTABLES "Build Runir executables." OFF)
option(RUNIR_BUILD_BENCHMARKS "Build Runir benchmark targets." OFF)
option(RUNIR_STDLIB_ASSERTIONS "Check bounds and preconditions of the standard library in Debug builds." ON)
# OFF compiles each source on its own: faster rebuilds after editing one, and compile_commands.json lists each source,
# which clang-tidy (peachycheck) needs.
option(RUNIR_UNITY_BUILD "Compile the sources of some directories as one translation unit each." ON)

# Build configuration

# Debug builds check the standard library's preconditions, such as the bounds of operator[]
# on std::vector, std::array and std::span (libstdc++; libc++ in its hardened mode). The
# definitions apply to this project's own targets only and do not change the ABI.
if(RUNIR_STDLIB_ASSERTIONS)
    add_compile_definitions(
        $<$<CONFIG:Debug>:_GLIBCXX_ASSERTIONS>
        "$<$<CONFIG:Debug>:_LIBCPP_HARDENING_MODE=(_LIBCPP_HARDENING_MODE_EXTENSIVE)>"
    )
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(
        CMAKE_BUILD_TYPE "Release" CACHE STRING
        "Choose the type of build, options are: Debug Release RelWithDebInfo MinSizeRel." FORCE
    )
endif()

add_compile_definitions(YGG_ENABLE_FMT_FORMATTERS=1)

if(RUNIR_HEADER_INSTANTIATION)
    add_compile_definitions(RUNIR_HEADER_INSTANTIATION)
endif()

if(MSVC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W1 /EHsc /bigobj /MP")
    string(APPEND CMAKE_EXE_LINKER_FLAGS " /IGNORE:4006,4044,4075")
else()
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    # Shadowed names hide the variable a statement meant; CI turns every warning into an error.
    add_compile_options(-Wall -Wextra -Wshadow)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        # GCC 13+ flags views returned from temporary views; views never refer to the temporary.
        add_compile_options(-Wno-dangling-reference)
    endif()

    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -Og -g2 -ggdb")
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
        # The debug strings of librunir_kr exceed 4 GiB, more than 32-bit DWARF offsets reach (the link fails with
        # "relocation truncated to fit ... .debug_str"); 64-bit DWARF offsets reach them. Code is unchanged.
        string(APPEND CMAKE_CXX_FLAGS_DEBUG " -gdwarf64")
        string(APPEND CMAKE_CXX_FLAGS_RELWITHDEBINFO " -gdwarf64")
    endif()
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        # Debug info in .dwo files beside the objects: the linker no longer merges it (librunir_kr's link drops from
        # about 14 GB to about 4 GB).
        string(APPEND CMAKE_CXX_FLAGS_DEBUG " -gsplit-dwarf")
    endif()
    set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO} -g2 -fno-omit-frame-pointer -fno-lto")

    if(
        RUNIR_USE_LLD
        AND (CMAKE_CXX_COMPILER_ID STREQUAL "Clang" OR CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
    )
        find_program(LLD_LINKER NAMES ld.lld)
        if(LLD_LINKER)
            message(STATUS "Using lld: ${LLD_LINKER}")
            add_link_options(-fuse-ld=lld)
        else()
            message(STATUS "lld not found, falling back to default linker")
        endif()
    elseif(RUNIR_USE_LLD AND RUNIR_ENABLE_LTO AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        message(STATUS "Skipping lld with GNU because GCC LTO requires the GCC linker plugin")
    endif()

    if(RUNIR_ENABLE_LTO AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -flto=auto")
        set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} -flto=auto")
        set(CMAKE_SHARED_LINKER_FLAGS_RELEASE "${CMAKE_SHARED_LINKER_FLAGS_RELEASE} -flto=auto")
        set(CMAKE_MODULE_LINKER_FLAGS_RELEASE "${CMAKE_MODULE_LINKER_FLAGS_RELEASE} -flto=auto")
    elseif(
        RUNIR_ENABLE_LTO
        AND APPLE
        AND (CMAKE_CXX_COMPILER_ID STREQUAL "Clang" OR CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
    )
        # ld64's LTO drops weak explicit instantiations that nothing inside a dylib calls. librunir_kr instantiates
        # symbol pools that only its includers call (the opt-in extern lists, template rule 9), so those would be
        # missing at link and import time.
        message(STATUS "Skipping LTO on Apple: ld64 does not export unused explicit instantiations under LTO")
    elseif(
        RUNIR_ENABLE_LTO
        AND (CMAKE_CXX_COMPILER_ID STREQUAL "Clang" OR CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
    )
        # ThinLTO reduces release compile and link costs compared with full LTO.
        set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -flto=thin")
        set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} -Wl,--thinlto-jobs=2")
        set(CMAKE_SHARED_LINKER_FLAGS_RELEASE "${CMAKE_SHARED_LINKER_FLAGS_RELEASE} -Wl,--thinlto-jobs=2")
        set(CMAKE_MODULE_LINKER_FLAGS_RELEASE "${CMAKE_MODULE_LINKER_FLAGS_RELEASE} -Wl,--thinlto-jobs=2")
    endif()
endif()

if(CMAKE_CONFIGURATION_TYPES)
    message(STATUS "Build configurations: ${CMAKE_CONFIGURATION_TYPES}")
else()
    message(STATUS "Build configuration: ${CMAKE_BUILD_TYPE}")
endif()

# Dependencies

set(RUNIR_YGGDRASIL_REQUIRED_VERSION 0.20.0)
set(RUNIR_TYR_REQUIRED_VERSION 0.24.0)
set(RUNIR_VEFR_REQUIRED_VERSION 0.10.0)

brokkr_find_python_native_prefix(pyurd URD_PREFIX)
brokkr_find_python_native_prefix(pyurd_native URD_NATIVE_PREFIX)
brokkr_find_python_native_prefix(pyyggdrasil YGGDRASIL_NATIVE_PREFIX)

find_package(
    yggdrasil ${RUNIR_YGGDRASIL_REQUIRED_VERSION}
    CONFIG REQUIRED
    PATHS ${CMAKE_PREFIX_PATH}
    NO_DEFAULT_PATH
)
if(yggdrasil_FOUND)
    message(STATUS "Found yggdrasil: ${yggdrasil_DIR} (found version ${yggdrasil_VERSION})")
endif()

brokkr_find_python_native_prefix(pypddl LOKI_NATIVE_PREFIX)
brokkr_find_python_native_prefix(pytyr TYR_NATIVE_PREFIX)
brokkr_register_python_native_runtime_prefix("pypddl/native" "${LOKI_NATIVE_PREFIX}")
brokkr_register_python_native_runtime_prefix("pytyr/native" "${TYR_NATIVE_PREFIX}")
brokkr_find_python_native_prefix(pyvefr VEFR_NATIVE_PREFIX)
brokkr_register_python_native_runtime_prefix("pyvefr/native" "${VEFR_NATIVE_PREFIX}")
brokkr_register_python_native_runtime_prefix("pyyggdrasil" "${YGGDRASIL_NATIVE_PREFIX}")
brokkr_register_python_native_runtime_prefix("pyurd_native" "${URD_NATIVE_PREFIX}")

find_package(fmt CONFIG REQUIRED PATHS ${CMAKE_PREFIX_PATH} NO_DEFAULT_PATH)
if(fmt_FOUND)
    message(STATUS "Found fmt: ${fmt_DIR} (found version ${fmt_VERSION})")
endif()

find_package(TBB CONFIG REQUIRED PATHS ${CMAKE_PREFIX_PATH} NO_DEFAULT_PATH)
if(TBB_FOUND)
    include_directories(${TBB_INCLUDE_DIRS})
    message(STATUS "Found TBB: ${TBB_DIR} (found version ${TBB_VERSION})")
endif()

find_package(
    tyr ${RUNIR_TYR_REQUIRED_VERSION}
    CONFIG REQUIRED COMPONENTS core
    PATHS ${CMAKE_PREFIX_PATH}
    NO_DEFAULT_PATH
)
if(tyr_FOUND)
    message(STATUS "Found tyr: ${tyr_DIR} (found version ${tyr_VERSION})")
endif()

find_package(vefr ${RUNIR_VEFR_REQUIRED_VERSION} CONFIG REQUIRED PATHS ${CMAKE_PREFIX_PATH} NO_DEFAULT_PATH)
message(STATUS "Found vefr: ${vefr_DIR} (found version ${vefr_VERSION})")

# Benchmark setup

if(RUNIR_BUILD_TESTS OR RUNIR_BUILD_EXECUTABLES)
    # Benchmark PDDL comes from the pypddl-datasets cache, resolved (and
    # downloaded on demand) at configure time.
    find_package(Python 3.11 REQUIRED COMPONENTS Interpreter)
    execute_process(
        COMMAND
            "${Python_EXECUTABLE}"
            -c
            "import pypddl_datasets, sys; sys.stdout.write(str(pypddl_datasets.data_root()))"
        OUTPUT_VARIABLE RUNIR_BENCHMARKS_DIR
        RESULT_VARIABLE RUNIR_BENCHMARKS_RESULT
    )
    if(NOT RUNIR_BENCHMARKS_RESULT EQUAL 0)
        message(
            FATAL_ERROR
            "Could not resolve the benchmark data root; install 'pypddl-datasets>=0.0.24,<0.1' into the configuring Python (${Python_EXECUTABLE})."
        )
    endif()
    message(STATUS "Benchmark data: ${RUNIR_BENCHMARKS_DIR}")
    add_compile_definitions(BENCHMARKS_DIR="${RUNIR_BENCHMARKS_DIR}")
endif()

# Targets

if(RUNIR_BUILD_TESTS)
    enable_testing()
endif()

add_subdirectory(src)

if(RUNIR_BUILD_EXECUTABLES)
    find_package(argparse CONFIG REQUIRED PATHS ${CMAKE_PREFIX_PATH} NO_DEFAULT_PATH)
    if(argparse_FOUND)
        message(STATUS "Found argparse: ${argparse_DIR} (found version ${argparse_VERSION})")
    endif()
    add_subdirectory(exe)
endif()

if(RUNIR_BUILD_PYRUNIR)
    add_subdirectory(python/src)
endif()

if(RUNIR_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(RUNIR_BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()

# Installation and package export

install(
    DIRECTORY "${PROJECT_SOURCE_DIR}/include/runir"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    COMPONENT runir
)


brokkr_install_locator(DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/runir/cmake" COMPONENT runir)

include(CMakePackageConfigHelpers)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/runirConfigVersion.cmake"
    VERSION ${runir_VERSION}
    COMPATIBILITY SameMinorVersion
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/Config.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/runirConfig.cmake"
    INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/runir"
    NO_CHECK_REQUIRED_COMPONENTS_MACRO
)

install(
    FILES
        "${CMAKE_CURRENT_BINARY_DIR}/runirConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/runirConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/runir"
    COMPONENT runir
)

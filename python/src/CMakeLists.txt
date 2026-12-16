find_package(
    Python 3.11 REQUIRED
    COMPONENTS Interpreter Development.Module
    OPTIONAL_COMPONENTS Development.SABIModule
)

find_package(nanobind CONFIG REQUIRED PATHS ${CMAKE_PREFIX_PATH} NO_DEFAULT_PATH)
message(STATUS "Found nanobind: ${nanobind_DIR} (found version ${nanobind_VERSION})")

brokkr_python_package_init(PYRUNIR pyrunir)

file(
    GLOB_RECURSE PYRUNIR_KR_SOURCES
    CONFIGURE_DEPENDS
    "pyrunir/kr/*.cpp"
)


nanobind_add_module(
    _pyrunir
    NB_SUPPRESS_WARNINGS
    module.cpp
    pyrunir/module.cpp
    pyrunir/datasets/config.cpp
    pyrunir/datasets/equivalence_graph.cpp
    pyrunir/datasets/module.cpp
    pyrunir/datasets/serialization.cpp
    pyrunir/datasets/state_graph.cpp
    pyrunir/datasets/task_class.cpp
    ${PYRUNIR_KR_SOURCES}
    BACKEND_MODULE nanobind_backend
)

target_link_libraries(_pyrunir PRIVATE runir::core)
# GCC 13's link-time optimization crashes inlining urd::python::bind_data across these bindings (internal compiler error
# in lto_tag_to_tree_code): they are compiled without it, the core library they link keeps it.
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 14)
    target_compile_options(_pyrunir PRIVATE -fno-lto)
endif()
# The bindings are the build's heaviest translation units: where memory is tight, cap how many compile at once
# (-DRUNIR_PYTHON_COMPILE_JOBS=6 at -j12 lowers the peak memory by about 4 GB in the same wall time; 4 is slower), so
# that they do not take every parallel slot at the same time.
set(RUNIR_PYTHON_COMPILE_JOBS "" CACHE STRING "Most pyrunir translation units compiled at once (Ninja); empty: no limit.")
brokkr_limit_compile_jobs(_pyrunir JOBS "${RUNIR_PYTHON_COMPILE_JOBS}")
# Batched merged below the heaviest TU; kr/description_logic/semantics and kr/policy exceed it merged, their sources sharing too
# little (kr/features and kr/description_logic/adaptors are not batched either), and so do the serialization hooks and conversions of
# each directory (serialization*.cpp, conversions.cpp: compiled alone).
brokkr_unity_directories(
    _pyrunir
    ENABLED ${RUNIR_UNITY_BUILD}
    DIRECTORIES
        pyrunir/datasets
        pyrunir/kr
        pyrunir/kr/relational/syntax
        pyrunir/kr/description_logic
        pyrunir/kr/classifier
)
file(GLOB_RECURSE PYRUNIR_SERIALIZATION_SOURCES CONFIGURE_DEPENDS "pyrunir/kr/*serialization*.cpp" "pyrunir/kr/*conversions.cpp")
set_source_files_properties(${PYRUNIR_SERIALIZATION_SOURCES} PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON)
# The grammars' bindings share much but exceed the heaviest translation unit merged whole: batched by at most 3 sources.
brokkr_unity_directories(_pyrunir ENABLED ${RUNIR_UNITY_BUILD} BATCH_SIZE 3 DIRECTORIES pyrunir/kr/description_logic/cnf_grammar pyrunir/kr/description_logic/grammar)
target_include_directories(_pyrunir PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

brokkr_python_module_rpaths(PYRUNIR _pyrunir)

install(TARGETS _pyrunir DESTINATION "pyrunir" COMPONENT pyrunir)

foreach(runir_target IN ITEMS core datasets kr)
    set_property(
        TARGET ${runir_target} PROPERTY INTERFACE_INCLUDE_DIRECTORIES
        "$<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>"
    )
endforeach()

brokkr_install_native_export(
    PKG_UPPER PYRUNIR
    PACKAGE pyrunir
    CONFIG_NAME runir
    NAMESPACE runir::
    EXPORT_NAME pyrunirRunirTargets
    EXPORT_FILE runirTargets.cmake
    TARGETS core datasets kr
    HEADER_DIRS "${CMAKE_SOURCE_DIR}/include/runir"
    CONFIG_TEMPLATE "${CMAKE_SOURCE_DIR}/Config.cmake.in"
    VERSION_FILE "${CMAKE_BINARY_DIR}/runirConfigVersion.cmake"
)

brokkr_install_runtime_path_fixup(PYRUNIR pyrunir)

set(PYRUNIR_GENERATED_VERSION_FILE "${CMAKE_CURRENT_BINARY_DIR}/pyrunir/_version.py")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/pyrunir")
file(WRITE "${PYRUNIR_GENERATED_VERSION_FILE}" "__version__ = \"${PROJECT_VERSION}\"\n")
install(
    FILES "${PYRUNIR_GENERATED_VERSION_FILE}"
    DESTINATION "pyrunir"
    COMPONENT pyrunir
)

brokkr_install_python_files(
    pyrunir "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        pyrunir/__init__.py
        pyrunir/__main__.py
        pyrunir/__init__.pyi
        pyrunir/py.typed
        pyrunir/datasets/__init__.py
        pyrunir/kr/__init__.py
        pyrunir/kr/datalog/__init__.py
        pyrunir/kr/datalog/adaptors/__init__.py
        pyrunir/kr/description_logic/__init__.py
        pyrunir/kr/description_logic/semantics/__init__.py
        pyrunir/kr/description_logic/grammar/__init__.py
        pyrunir/kr/description_logic/cnf_grammar/__init__.py
        pyrunir/kr/features/__init__.py
        pyrunir/kr/description_logic/adaptors/__init__.py
        pyrunir/kr/indexicals/__init__.py
        pyrunir/kr/indexicals/adaptors/__init__.py
        pyrunir/kr/measures/__init__.py
        pyrunir/kr/measures/adaptors/__init__.py
        pyrunir/kr/policy/__init__.py
        pyrunir/kr/policy/explore/__init__.py
        pyrunir/kr/policy/explore/graph.py
        pyrunir/kr/policy/explore/results.py
        pyrunir/kr/policy/explore/session.py
        pyrunir/kr/policy/explore/server.py
        pyrunir/kr/relational/__init__.py
        pyrunir/kr/relational/adaptors/__init__.py
        pyrunir/kr/relational/expression/__init__.py
        pyrunir/kr/classifier/__init__.py
)

brokkr_install_provider_env(
    PYRUNIR pyrunir
    PREFIXES "${LOKI_NATIVE_PREFIX}" "${TYR_NATIVE_PREFIX}" "${YGGDRASIL_NATIVE_PREFIX}" "${URD_NATIVE_PREFIX}" "${VEFR_NATIVE_PREFIX}"
)

brokkr_install_python_stubs(
    PYRUNIR pyrunir
    MODULE pyrunir._pyrunir
    PRIVATE_MODULE _pyrunir
    RENAME_PACKAGES pyrunir pytyr pypddl pyyggdrasil pyvefr
)

# pyrunir/kr/__init__.py re-exports pyyggdrasil's ParseError and SemanticError. nanobind's stub
# generator leaves out names that another package defines, so the installed stub, which type checkers
# read instead of __init__.py, gets the same re-export (once: an existing stub is kept on reinstall).
install(CODE [[
    set(pyrunir_kr_stub "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/pyrunir/kr/__init__.pyi")
    set(pyrunir_reexport "from pyyggdrasil.diagnostics import ParseError as ParseError, SemanticError as SemanticError")
    file(READ "${pyrunir_kr_stub}" pyrunir_kr_stub_content)
    string(FIND "${pyrunir_kr_stub_content}" "${pyrunir_reexport}" pyrunir_reexport_position)
    if(pyrunir_reexport_position EQUAL -1)
        file(APPEND "${pyrunir_kr_stub}" "\n${pyrunir_reexport}\n")
    endif()
]] COMPONENT pyrunir)

add_custom_target(pyrunir_wheel DEPENDS _pyrunir)

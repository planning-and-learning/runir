# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

"""Python bindings for the runir planning and learning library."""

import pathlib as _pathlib
import tomllib as _tomllib
from importlib import import_module as _import_module
from importlib import metadata as _metadata

# Load native dependency packages before this package loads native extensions.
_import_module("pypddl")
_import_module("pytyr")
_import_module("pyyggdrasil")
# pyvefr registers the types the algorithms on runir's graphs share (Edge, Visitor, the certificates, ...).
_import_module("pyvefr")

from pyrunir import (
    datasets as datasets,
    kr as kr,
)


def source_version() -> str:
    """Return the version from the nearest enclosing pyproject.toml with a [project] table, or 0.0.0."""
    for parent in _pathlib.Path(__file__).resolve().parents:
        pyproject = parent / "pyproject.toml"
        if not pyproject.exists():
            continue

        project_version = _tomllib.loads(pyproject.read_text(encoding="utf-8")).get("project", {}).get("version")
        if project_version is not None:
            return project_version

    return "0.0.0"


try:
    __version__ = _metadata.version("pyrunir")
except _metadata.PackageNotFoundError:
    __version__ = source_version()


def native_prefix() -> _pathlib.Path:
    """Return the install prefix of the native runir library: the bundled `native` dir or an enclosing prefix."""
    package_dir = _pathlib.Path(__file__).resolve().parent
    native_dir = package_dir / "native"
    if (native_dir / "include" / "runir").is_dir():
        return native_dir
    for parent in package_dir.parents:
        if (parent / "include" / "runir").is_dir():
            return parent
    return native_dir


def native_include_dir() -> _pathlib.Path:
    """Return the directory containing the runir C++ headers."""
    return native_prefix() / "include"


def native_lib_dir() -> _pathlib.Path:
    """Return the directory containing the native runir libraries (`lib` or `lib64`)."""
    native_dir = native_prefix()
    for lib_dir_name in ("lib", "lib64"):
        lib_dir = native_dir / lib_dir_name
        if lib_dir.is_dir():
            return lib_dir
    return native_dir / "lib"


def cmake_prefix() -> _pathlib.Path:
    """Return the prefix to put on CMAKE_PREFIX_PATH to find runir via find_package."""
    return native_prefix()


def cmake_dir() -> _pathlib.Path:
    """Return the directory containing runirConfig.cmake."""
    prefix = native_prefix()
    for lib_dir_name in ("lib", "lib64"):
        candidate = prefix / lib_dir_name / "cmake" / "runir"
        if (candidate / "runirConfig.cmake").is_file():
            return candidate

    msg = f"runirConfig.cmake not found under {prefix}; the installed pyrunir is too old or incomplete."
    raise FileNotFoundError(msg)

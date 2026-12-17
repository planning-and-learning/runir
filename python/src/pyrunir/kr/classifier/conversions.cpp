// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The conversions from Python of the builders of the classifiers' records (conversions.hpp).

#include "pyrunir/kr/classifier/conversions.hpp"

#include "pyrunir/kr/description_logic/conversions.hpp"

#include <nanobind/stl/optional.h>
#include <nanobind/stl/shared_ptr.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/string_view.h>
#include <nanobind/stl/variant.h>
#include <nanobind/stl/vector.h>
#include <urd/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

URD_PYTHON_CONVERSIONS(, runir::kr::classifier::Repository, ygg::formalism::symbol_types_t<runir::kr::classifier::Repository>, 3)

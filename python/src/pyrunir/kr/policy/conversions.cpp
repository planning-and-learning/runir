// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The conversions from Python of the builders of the policy language's programs and of its execution control's records (conversions.hpp), with what their builders
// hold complete (the program executors' bindings bind them).

#include "pyrunir/kr/policy/conversions.hpp"

#include <functional>
#include <nanobind/stl/chrono.h>
#include <nanobind/stl/function.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/pair.h>
#include <nanobind/stl/shared_ptr.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/string_view.h>
#include <nanobind/stl/variant.h>
#include <nanobind/stl/vector.h>
#include <optional>
#include <runir/kr/relational/syntax/query_repository.hpp>
#include <runir/kr/dl/syntax/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/dl/semantics/evaluation_policy.hpp>
#include <runir/kr/features/declarations.hpp>
#include <runir/kr/features/dl/semantics/evaluation.hpp>
#include "runir/kr/policy/semantics/successor_expander_impl.hpp"
#include <runir/kr/policy/semantics/evaluation_environment.hpp>
#include <runir/kr/policy/syntax/formatter.hpp>
#include <runir/kr/policy/semantics/program_executor.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/task_context.hpp>
#include <string>
#include <tyr/planning/declarations.hpp>
#include <urd/dot.hpp>
#include <urd/python/bindings.hpp>
#include <urd/python/graphs.hpp>
#include <utility>
#include <vefr/python/bindings.hpp>
#include <yggdrasil/python/bindings.hpp>

URD_PYTHON_CONVERSIONS(, runir::kr::policy::Repository, ygg::formalism::symbol_types_t<runir::kr::policy::Repository>, 42)
URD_PYTHON_CONVERSIONS(, runir::kr::policy::ControlRepository, ygg::formalism::symbol_types_t<runir::kr::policy::ControlRepository>, 3)

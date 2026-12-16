// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The writers of the policy language's control and execution repositories, apart from its formalism repository's
// (formatter_0.cpp) so that no one source writes them all (brokkr's template rule T5). The formatters of every type the
// records' fields hold, as policy/syntax/formatter_feature.cpp sees them: the writers below write each field as the library's other sources
// would.
#include "runir/kr/description_logic/declarations_instantiations.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/description_logic/semantics/declarations_instantiations.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/description_logic/inputs/syntax/input_view.hpp"
#include "runir/kr/description_logic/semantics/constructor_view.hpp"
#include "runir/kr/description_logic/semantics/denotation_view.hpp"
#include "runir/kr/description_logic/syntax/formatter.hpp"
#include "runir/kr/policy/declarations_instantiations.hpp"
#include "runir/kr/policy/syntax/condition_view.hpp"
#include "runir/kr/policy/syntax/effect_view.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_view.hpp"
#include "runir/kr/datalog/outputs/syntax/feature_view.hpp"
#include "runir/kr/measures/outputs/syntax/feature_view.hpp"
#include "runir/kr/relational/outputs/syntax/feature_view.hpp"
#include "runir/kr/indexicals/outputs/syntax/feature_view.hpp"
#include "runir/kr/policy/semantics/execution_repository.hpp"
#include "runir/kr/policy/semantics/execution_declarations_instantiations.hpp"
#include "runir/kr/policy/semantics/execution_data.hpp"
#include "runir/kr/policy/semantics/execution_repository_types.hpp"
#include "runir/kr/policy/syntax/repository.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/policy/syntax/formatter.hpp"
#include "runir/kr/policy/semantics/proof_status.hpp"
#include "runir/kr/task_context.hpp"

#include <tyr/formalism/declarations_instantiations.hpp>
#include <tyr/planning/declarations_instantiations.hpp>
#include <urd/format.hpp>
#include <urd/out_of_line_instantiations.hpp>
#include <yggdrasil/formatting/cista_formatters.hpp>

// The writers of runir::kr::policy::ControlRepository's builders and their views, and the comparisons and hashes of the builders
// (urd::out_of_line: runir/kr/policy/declarations.hpp).
URD_OUT_OF_LINE(runir::kr::policy::ControlRepository, 3)

// The writers of runir::kr::policy::GroundExecutionRepository's builders and their views, and the comparisons and hashes of the builders
// (urd::out_of_line: runir/kr/policy/declarations.hpp).
URD_OUT_OF_LINE(runir::kr::policy::GroundExecutionRepository, 1)

// The writers of runir::kr::policy::LiftedExecutionRepository's builders and their views, and the comparisons and hashes of the builders
// (urd::out_of_line: runir/kr/policy/declarations.hpp).
URD_OUT_OF_LINE(runir::kr::policy::LiftedExecutionRepository, 1)

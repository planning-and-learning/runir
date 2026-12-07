// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The writers of the ext family's control and execution repositories, apart from its formalism repository's
// (formatter_ext_0.cpp) so that no one source writes them all (brokkr's template rule T5). The formatters of every type the
// records' fields hold, as ps/formatter.cpp sees them: the writers below write each field as the library's other sources
// would.
#include "runir/kr/dl/declarations_instantiations.hpp"
#include "runir/kr/dl/repository.hpp"
#include "runir/kr/dl/semantics/declarations_instantiations.hpp"
#include "runir/kr/dl/semantics/denotation_repository.hpp"
#include "runir/kr/dl/semantics/formatter.hpp"
#include "runir/kr/ps/base/repository.hpp"
#include "runir/kr/ps/declarations_instantiations.hpp"
#include "runir/kr/ps/dl/condition_view.hpp"
#include "runir/kr/ps/dl/effect_view.hpp"
#include "runir/kr/ps/dl/feature_view.hpp"
#include "runir/kr/ps/execution_repository.hpp"
#include "runir/kr/ps/ext/declarations_instantiations.hpp"
#include "runir/kr/ps/ext/execution_data.hpp"
#include "runir/kr/ps/ext/execution_repository_types.hpp"
#include "runir/kr/ps/ext/repository.hpp"
#include "runir/kr/ps/feature_view.hpp"
#include "runir/kr/ps/formatter.hpp"
#include "runir/kr/ps/icp/execution_data.hpp"
#include "runir/kr/ps/icp/repository.hpp"
#include "runir/kr/ps/proof_status.hpp"
#include "runir/kr/task_context.hpp"

#include <tyr/formalism/declarations_instantiations.hpp>
#include <tyr/planning/declarations_instantiations.hpp>
#include <urd/format.hpp>
#include <urd/out_of_line_instantiations.hpp>
#include <yggdrasil/formatting/cista_formatters.hpp>

// The writers of runir::kr::ps::ext::ControlRepository's builders and their views, and the comparisons and hashes of the builders
// (urd::out_of_line: runir/kr/ps/declarations.hpp).
URD_OUT_OF_LINE(runir::kr::ps::ext::ControlRepository, 2)

// The writers of runir::kr::ps::ext::GroundExecutionRepository's builders and their views, and the comparisons and hashes of the builders
// (urd::out_of_line: runir/kr/ps/declarations.hpp).
URD_OUT_OF_LINE(runir::kr::ps::ext::GroundExecutionRepository, 1)

// The writers of runir::kr::ps::ext::LiftedExecutionRepository's builders and their views, and the comparisons and hashes of the builders
// (urd::out_of_line: runir/kr/ps/declarations.hpp).
URD_OUT_OF_LINE(runir::kr::ps::ext::LiftedExecutionRepository, 1)

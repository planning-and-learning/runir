// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The formatters of every type the records' fields hold, as policy/syntax/formatter_feature.cpp sees them: the writers below write each
// field as the library's other sources would.
#include "runir/kr/description_logic/declarations_instantiations.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/description_logic/inputs/syntax/input_view.hpp"
#include "runir/kr/description_logic/semantics/constructor_view.hpp"
#include "runir/kr/description_logic/semantics/denotation_view.hpp"
#include "runir/kr/description_logic/syntax/formatter.hpp"
#include "runir/kr/policy/syntax/condition_view.hpp"
#include "runir/kr/policy/syntax/effect_view.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_view.hpp"
#include "runir/kr/datalog/outputs/syntax/feature_view.hpp"
#include "runir/kr/measures/outputs/syntax/feature_view.hpp"
#include "runir/kr/relational/outputs/syntax/feature_view.hpp"
#include "runir/kr/indexicals/outputs/syntax/feature_view.hpp"
#include "runir/kr/policy/semantics/execution_repository.hpp"
#include "runir/kr/policy/declarations_instantiations.hpp"
#include "runir/kr/policy/semantics/execution_data.hpp"
#include "runir/kr/policy/semantics/execution_repository_types.hpp"
#include "runir/kr/policy/syntax/repository.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/policy/syntax/formatter.hpp"
#include "runir/kr/policy/semantics/proof_status.hpp"
#include "runir/kr/task_context.hpp"

#include <boost/mp11.hpp>
#include <tyr/formalism/declarations_instantiations.hpp>
#include <urd/format.hpp>
#include <urd/out_of_line_instantiations.hpp>
#include <yggdrasil/formatting/cista_formatters.hpp>

// The writers of runir::kr::policy::Repository's builders and their views, and the comparisons and hashes of the builders,
// of its kinds 0 to 16 of 30 (urd::out_of_line: runir/kr/policy/declarations.hpp), split over two sources so that no
// one source writes them all (brokkr's template rule T5).
// The number of the repository's kinds, which the two halves cover.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<urd::out_of_line<runir::kr::policy::Repository>::kinds>::value == 30);
URD_OUT_OF_LINE_KINDS(runir::kr::policy::Repository, 0, 16)

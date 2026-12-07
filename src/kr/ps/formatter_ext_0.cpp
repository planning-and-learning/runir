// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The formatters of every type the records' fields hold, as ps/formatter.cpp sees them: the writers below write each
// field as the library's other sources would.
#include "runir/kr/dl/declarations_instantiations.hpp"
#include "runir/kr/dl/repository.hpp"
#include "runir/kr/dl/semantics/denotation_repository.hpp"
#include "runir/kr/dl/semantics/formatter.hpp"
#include "runir/kr/ps/base/repository.hpp"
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

#include <boost/mp11.hpp>
#include <tyr/formalism/declarations_instantiations.hpp>
#include <urd/format.hpp>
#include <urd/out_of_line_instantiations.hpp>
#include <yggdrasil/formatting/cista_formatters.hpp>

// The writers of runir::kr::ps::ext::Repository's builders and their views, and the comparisons and hashes of the builders,
// of its kinds 0 to 26 of 51 (urd::out_of_line: runir/kr/ps/ext/declarations.hpp), split over two sources so that no
// one source writes them all (brokkr's template rule T5).
// The number of the repository's kinds, which the two halves cover.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<urd::out_of_line<runir::kr::ps::ext::Repository>::kinds>::value == 51);
URD_OUT_OF_LINE_KINDS(runir::kr::ps::ext::Repository, 0, 26)

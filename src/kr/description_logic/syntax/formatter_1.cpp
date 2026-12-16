// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The formatters of every type the records' fields hold, as dl/syntax/formatter.cpp sees them: the writers below write each
// field as the library's other sources would.
#include "runir/kr/description_logic/syntax/cnf_grammar/repository.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/formatter.hpp"
#include "runir/kr/description_logic/declarations_instantiations.hpp"
#include "runir/kr/description_logic/syntax/formatter.hpp"
#include "runir/kr/description_logic/syntax/grammar/repository.hpp"
#include "runir/kr/description_logic/syntax/grammar/formatter.hpp"
#include "runir/kr/description_logic/syntax/record_view.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/description_logic/semantics/formatter.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <fmt/format.h>
#include <fmt/ranges.h>
#include <ranges>
#include <string_view>
#include <type_traits>
#include <tyr/formalism/declarations_instantiations.hpp>
#include <urd/elements/concepts.hpp>
#include <urd/format.hpp>
#include <urd/out_of_line_instantiations.hpp>
#include <utility>
#include <yggdrasil/formatting/cista_formatters.hpp>

// The writers of the constructor repository's builders and their views, and the comparisons and hashes of the builders,
// of its kinds 23 to 46 of 46 (urd::out_of_line: runir/kr/description_logic/declarations.hpp), split over two sources so that no one
// source writes them all (brokkr's template rule T5).
// The number of the repository's kinds, which the two halves cover.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<urd::out_of_line<runir::kr::description_logic::Repository>::kinds>::value == 46);
URD_OUT_OF_LINE_KINDS(runir::kr::description_logic::Repository, 23, 46)

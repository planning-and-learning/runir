// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The formatters of every type the records' fields hold, as dl/syntax/formatter.cpp sees them: the writers below write each
// field as the library's other sources would.
#include "runir/kr/dl/syntax/cnf_grammar/constructor_repository.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/formatter.hpp"
#include "runir/kr/dl/declarations_instantiations.hpp"
#include "runir/kr/dl/syntax/formatter.hpp"
#include "runir/kr/dl/syntax/grammar/constructor_repository.hpp"
#include "runir/kr/dl/syntax/grammar/formatter.hpp"
#include "runir/kr/dl/syntax/record_view.hpp"
#include "runir/kr/dl/syntax/repository.hpp"
#include "runir/kr/dl/semantics/formatter.hpp"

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
// of its kinds 57 to 114 of 114 (urd::out_of_line: runir/kr/dl/declarations.hpp), split over two sources so that no one
// source writes them all (brokkr's template rule T5).
// The number of the repository's kinds, which the two halves cover.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<urd::out_of_line<runir::kr::dl::ConstructorRepository>::kinds>::value == 114);
URD_OUT_OF_LINE_KINDS(runir::kr::dl::ConstructorRepository, 57, 114)

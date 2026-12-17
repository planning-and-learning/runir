// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/classifier/syntax/repository.hpp"

#include "runir/kr/classifier/syntax/repository_instantiations.hpp"
#include "runir/kr/description_logic/declarations_instantiations.hpp"

#include <tyr/formalism/declarations_instantiations.hpp>
#include <urd/format.hpp>
#include <urd/out_of_line_instantiations.hpp>
#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>
#include <yggdrasil/formatting/cista_formatters.hpp>

// The repository's symbols, which the library's other sources only declare (yggdrasil/formalism/symbol_context.hpp).
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::classifier::Repository, 3)
YGG_FORMALISM_BUILDER(, runir::kr::classifier::Builder, 3)
YGG_FORMALISM_INTERNING(, runir::kr::classifier::Builder, 0, 3)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::classifier::Builder, 0, 3)

// The writers of runir::kr::classifier::Repository's builders and their views, and the comparisons and hashes of the
// builders (urd::out_of_line: runir/kr/classifier/declarations.hpp).
URD_OUT_OF_LINE(runir::kr::classifier::Repository, 3)

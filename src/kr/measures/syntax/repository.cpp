// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/measures/syntax/construction.hpp"
#include "runir/kr/measures/syntax/repository.hpp"

#include "runir/kr/measures/syntax/repository_instantiations.hpp"

#include <urd/out_of_line_instantiations.hpp>
#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

// The repository's symbols, which the library's other sources only declare (yggdrasil/formalism/symbol_context.hpp).
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::measures::Repository, 6)
YGG_FORMALISM_BUILDER(, runir::kr::measures::Builder, 6)
YGG_FORMALISM_INTERNING(, runir::kr::measures::Builder, 0, 6)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::measures::Builder, 0, 6)

// The writers of runir::kr::measures::Repository's builders and their views, and the comparisons and hashes of the
// builders (urd::out_of_line: runir/kr/measures/outputs/declarations.hpp).
URD_OUT_OF_LINE(runir::kr::measures::Repository, 6)

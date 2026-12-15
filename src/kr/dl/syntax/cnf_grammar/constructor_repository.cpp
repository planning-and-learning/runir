// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/dl/syntax/cnf_grammar/constructor_repository.hpp"

#include "runir/kr/dl/syntax/cnf_grammar/constructor_repository_instantiations.hpp"

#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

// The repository's symbols, which the library's other sources only declare (yggdrasil/formalism/symbol_context.hpp).
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::dl::cnf_grammar::ConstructorRepository, 62)
YGG_FORMALISM_INTERNING(, runir::kr::dl::cnf_grammar::Builder, 0, 62)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::dl::cnf_grammar::Builder, 0, 62)

// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/dl/grammar/constructor_repository.hpp"

#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

// The repository's symbols, which the library's other sources only declare (yggdrasil/formalism/symbol_context.hpp).
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::dl::grammar::ConstructorRepository, 58)
YGG_FORMALISM_BUILDER(, runir::kr::dl::grammar::Builder, 58)
YGG_FORMALISM_INTERNING(, runir::kr::dl::grammar::Builder, 0, 58)

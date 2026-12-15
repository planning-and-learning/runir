// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/dl/syntax/grammar/constructor_repository.hpp"
#include "runir/kr/dl/syntax/grammar/constructor_repository_instantiations.hpp"

#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

// The repository's symbol keys 29..57 and its builder's types 29..57 (dl/syntax/grammar/constructor_repository.cpp).
YGG_FORMALISM_PART_KEYS(, runir::kr::dl::grammar::ConstructorRepository, 0, 29, 58)
YGG_FORMALISM_BUILDER_TYPES(, runir::kr::dl::grammar::Builder, 29, 58)
YGG_FORMALISM_INTERNING(, runir::kr::dl::grammar::Builder, 29, 58)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::dl::grammar::Builder, 29, 58)

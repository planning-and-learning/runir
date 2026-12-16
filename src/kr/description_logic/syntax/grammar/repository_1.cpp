// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/syntax/grammar/repository.hpp"
#include "runir/kr/description_logic/syntax/grammar/repository_instantiations.hpp"

#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

// The repository's symbol keys 29..56 and its builder's types 29..56 (dl/syntax/grammar/repository.cpp).
YGG_FORMALISM_PART_KEYS(, runir::kr::description_logic::grammar::Repository, 0, 23, 45)
YGG_FORMALISM_BUILDER_TYPES(, runir::kr::description_logic::grammar::Builder, 23, 45)
YGG_FORMALISM_INTERNING(, runir::kr::description_logic::grammar::Builder, 23, 45)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::description_logic::grammar::Builder, 23, 45)

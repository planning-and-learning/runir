// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/dl/syntax/repository_impl.hpp"
#include "runir/kr/dl/syntax/repository_instantiations.hpp"

#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

// The repository's symbol keys 38..75 and its builder's types 38..75 (dl/syntax/repository.cpp).
YGG_FORMALISM_PART_KEYS(, runir::kr::dl::ConstructorRepository, 0, 38, 76)
YGG_FORMALISM_BUILDER_TYPES(, runir::kr::dl::Builder, 38, 76)
YGG_FORMALISM_INTERNING(, runir::kr::dl::Builder, 38, 76)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::dl::Builder, 38, 76)

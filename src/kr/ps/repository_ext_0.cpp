// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/ps/ext/execution_data.hpp"
#include "runir/kr/ps/ext/repository.hpp"
#include "runir/kr/ps/ext/repository_instantiations.hpp"

#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

// The ext family's repository's symbol keys 0..25 and its builder's types 0..25 (ps/repository_ext.cpp).
YGG_FORMALISM_PART_KEYS(, runir::kr::ps::ext::Repository, 0, 0, 26)
YGG_FORMALISM_BUILDER_TYPES(, runir::kr::ps::ext::Builder, 0, 26)
YGG_FORMALISM_INTERNING(, runir::kr::ps::ext::Builder, 0, 26)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::ps::ext::Builder, 0, 26)

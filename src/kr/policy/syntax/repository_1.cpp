// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/semantics/execution_data.hpp"
#include "runir/kr/policy/syntax/repository.hpp"
#include "runir/kr/policy/syntax/repository_instantiations.hpp"

#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

// The policy language's repository's symbol keys 21..41 and its builder's types 21..41 (policy/syntax/repository.cpp).
YGG_FORMALISM_PART_KEYS(, runir::kr::policy::Repository, 0, 21, 42)
YGG_FORMALISM_BUILDER_TYPES(, runir::kr::policy::Builder, 21, 42)
YGG_FORMALISM_INTERNING(, runir::kr::policy::Builder, 21, 42)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::policy::Builder, 21, 42)

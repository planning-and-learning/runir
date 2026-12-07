// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/ps/icp/execution_data.hpp"
#include "runir/kr/ps/icp/repository.hpp"
#include "runir/kr/ps/icp/repository_instantiations.hpp"

#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

// The symbols and builders of the icp family's repository (ps/repository.cpp).
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::ps::icp::Repository, 30)
YGG_FORMALISM_BUILDER(, runir::kr::ps::icp::Builder, 30)
YGG_FORMALISM_INTERNING(, runir::kr::ps::icp::Builder, 0, 30)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::ps::icp::Builder, 0, 30)

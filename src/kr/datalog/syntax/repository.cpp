// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/datalog/syntax/repository.hpp"

#include "runir/kr/datalog/syntax/relation_symbol_builder.hpp"
#include "runir/kr/datalog/syntax/atom_builder.hpp"
#include "runir/kr/datalog/syntax/aggregate_builder.hpp"
#include "runir/kr/datalog/syntax/rule_builder.hpp"
#include "runir/kr/datalog/syntax/program_builder.hpp"
#include "runir/kr/datalog/syntax/construction.hpp"
#include "runir/kr/datalog/syntax/repository_instantiations.hpp"

#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/layer.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

// The repository's symbols, which the library's other sources only declare (yggdrasil/formalism/symbol_context.hpp).
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::datalog::Repository, 6)
YGG_FORMALISM_BUILDER(, runir::kr::datalog::Builder, 6)
YGG_FORMALISM_INTERNING(, runir::kr::datalog::Builder, 0, 6)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::datalog::Builder, 0, 6)

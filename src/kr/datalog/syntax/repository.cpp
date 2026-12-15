// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/datalog/syntax/repository.hpp"

#include "runir/kr/datalog/syntax/builder.hpp"
#include "runir/kr/datalog/syntax/construction.hpp"
#include "runir/kr/datalog/syntax/repository_instantiations.hpp"

#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/layer.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

namespace runir::kr::datalog
{
// Numbered as yggdrasil's layers are, from the one process-wide counter, so that no two contexts share a number.
ProgramRepository::ProgramRepository() : m_index(ygg::next_layer()) {}

ProgramRepository::~ProgramRepository() = default;
}

// The repository's symbols, which the library's other sources only declare (yggdrasil/formalism/symbol_context.hpp).
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::datalog::ProgramRepository, 5)
YGG_FORMALISM_BUILDER(, runir::kr::datalog::ProgramBuilder, 5)
YGG_FORMALISM_INTERNING(, runir::kr::datalog::ProgramBuilder, 0, 5)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::datalog::ProgramBuilder, 0, 5)

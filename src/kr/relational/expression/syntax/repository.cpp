// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/relational/expression/syntax/repository_impl.hpp"
#include "runir/kr/relational/expression/syntax/repository_instantiations.hpp"

#include <cstddef>
#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

// The repository's symbols and its builder, which the library's other sources only declare
// (yggdrasil/formalism/symbol_context.hpp, builder.hpp).
constexpr auto kind_count = std::size_t { 21 };
static_assert(boost::mp11::mp_size<ygg::formalism::detail::SymbolContextOf<runir::kr::relational::expression::Repository>::SymbolTypes>::value == kind_count);
static_assert(boost::mp11::mp_size<runir::kr::relational::expression::Builder::Types>::value == kind_count);

YGG_FORMALISM_SYMBOL_CONTEXT_MEMBERS(, runir::kr::relational::expression::Repository)
YGG_FORMALISM_BUILDER_MEMBERS(, runir::kr::relational::expression::Builder)
YGG_FORMALISM_PART_KEYS(, runir::kr::relational::expression::Repository, 0, 0, 21)
YGG_FORMALISM_BUILDER_TYPES(, runir::kr::relational::expression::Builder, 0, 21)
YGG_FORMALISM_INTERNING(, runir::kr::relational::expression::Builder, 0, 21)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::relational::expression::Builder, 0, 21)

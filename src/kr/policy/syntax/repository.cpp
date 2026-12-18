// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/syntax/repository.hpp"

#include "runir/kr/policy/semantics/execution_data.hpp"

#include <boost/mp11.hpp>
#include <cstddef>
#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

// The symbols and builders of the policy language's repository (policy/syntax/repository.hpp): their construction here, a range of the
// symbols' keys and the builder's types in each of repository_{0,1}.cpp, so that no one source holds them all
// (brokkr's template rule T5). The count the sources' ranges cover: the repository's symbols and its builder's types
// alike.
constexpr auto kind_count = std::size_t { 27 };
static_assert(boost::mp11::mp_size<ygg::formalism::detail::SymbolContextOf<runir::kr::policy::Repository>::SymbolTypes>::value == kind_count);
static_assert(boost::mp11::mp_size<runir::kr::policy::Builder::Types>::value == kind_count);
YGG_FORMALISM_SYMBOL_CONTEXT_MEMBERS(, runir::kr::policy::Repository)
YGG_FORMALISM_BUILDER_MEMBERS(, runir::kr::policy::Builder)

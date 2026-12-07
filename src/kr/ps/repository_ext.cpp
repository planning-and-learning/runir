// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/ps/ext/execution_data.hpp"
#include "runir/kr/ps/ext/repository.hpp"

#include <boost/mp11.hpp>
#include <cstddef>
#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

// The symbols and builders of the ext family's repository (ps/repository.cpp): their construction here, a range of the
// symbols' keys and the builder's types in each of repository_ext_{0,1}.cpp, so that no one source holds them all
// (brokkr's template rule T5). The count the sources' ranges cover: the repository's symbols and its builder's types
// alike.
constexpr auto kind_count = std::size_t { 51 };
static_assert(boost::mp11::mp_size<ygg::formalism::detail::SymbolContextOf<runir::kr::ps::ext::Repository>::SymbolTypes>::value == kind_count);
static_assert(boost::mp11::mp_size<runir::kr::ps::ext::Builder::Types>::value == kind_count);
YGG_FORMALISM_SYMBOL_CONTEXT_MEMBERS(, runir::kr::ps::ext::Repository)
YGG_FORMALISM_BUILDER_MEMBERS(, runir::kr::ps::ext::Builder)

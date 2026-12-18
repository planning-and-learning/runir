// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/declarations.hpp"

#include <concepts>
#include <runir/kr/policy/syntax/module_symbol_data.hpp>
#include <runir/kr/policy/syntax/module_symbol_view.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::tests::policy_module_symbol
{

using Entity = kr::policy::ModuleSymbol;
using Index = urd::index<Entity>;
using Data = urd::data<Entity>;
using View = urd::index_view<Entity, kr::policy::Repository>;

static_assert(std::constructible_from<Index, ygg::uint_t>);
static_assert(std::totally_ordered<Index>);
static_assert(std::totally_ordered<Data>);
static_assert(std::totally_ordered<View>);
static_assert(std::same_as<View, kr::policy::ModuleSymbolView>);
static_assert(requires(Data& data) {
    data.index;
    data.name;
});
static_assert(requires(const View& view) {
    view.index();
    view.name();
});

}

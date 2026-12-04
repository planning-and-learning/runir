// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/ps/ext/declarations.hpp"

#include <concepts>
#include <runir/kr/ps/ext/repository.hpp>
#include <runir/kr/ps/rule_variant_data.hpp>
#include <runir/kr/ps/rule_variant_view.hpp>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::tests::ps_ext_rule_variant
{

using Entity = kr::ps::Rule<kr::ExtFamilyTag>;
using Index = urd::index<Entity>;
using Data = urd::data<Entity>;
using View = urd::index_view<Entity, kr::ps::ext::Repository>;

static_assert(std::constructible_from<Index, ygg::uint_t>);
static_assert(std::totally_ordered<Index>);
static_assert(std::totally_ordered<Data>);
static_assert(std::totally_ordered<View>);
static_assert(std::same_as<View, kr::ps::ext::RuleVariantView>);
static_assert(requires(Data& data) {
    data.index;
    data.symbol;
    data.variant;
});
static_assert(requires(const View& view) {
    view.index();
    view.symbol();
    view.variant();
});

static_assert(requires(kr::ps::ext::Repository& repository, urd::data<kr::ps::Rule<kr::BaseFamilyTag>>& data) {
    canonicalize(data);
    { is_canonical(data) } -> std::same_as<bool>;
    repository.insert(data);
});

}

// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/syntax/cnf_grammar/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <runir/kr/description_logic/syntax/cnf_grammar/repository.hpp>
#include <runir/kr/description_logic/syntax/cnf_grammar/substitution_rule_data.hpp>
#include <runir/kr/description_logic/syntax/cnf_grammar/substitution_rule_view.hpp>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::tests::description_logic_cnf_grammar_substitution_rule
{

namespace
{

template<typename T, typename Repository>
concept IndexedDataView = std::constructible_from<urd::index<T>, ygg::uint_t> && urd::Identifiable<urd::index<T>> && urd::Identifiable<urd::data<T>>
                          && urd::Identifiable<urd::index_view<T, Repository>> && std::totally_ordered<urd::index<T>> && std::totally_ordered<urd::data<T>>
                          && std::totally_ordered<urd::index_view<T, Repository>> && requires(urd::data<T>& data, const urd::index_view<T, Repository>& view) {
                                 data.index;
                                 data.lhs;
                                 data.rhs;
                                 view.index();
                                 view.lhs();
                                 view.rhs();
                             };

template<typename... Ts>
consteval bool indexed_data_views(boost::mp11::mp_list<Ts...>)
{ return (IndexedDataView<Ts, kr::description_logic::cnf_grammar::Repository> && ...); }

template<typename Category>
consteval bool view_alias()
{
    using Entity = kr::description_logic::cnf_grammar::SubstitutionRule<Category>;
    using View = urd::index_view<Entity, kr::description_logic::cnf_grammar::Repository>;
    static_assert(std::same_as<View, kr::description_logic::cnf_grammar::SubstitutionRuleView<Category>>);
    if constexpr (false)
        return std::same_as<View, kr::description_logic::cnf_grammar::SubstitutionRuleView<Category>>;
    else
        return true;
}

template<typename... Categories>
consteval bool view_aliases(boost::mp11::mp_list<Categories...>)
{ return (view_alias<Categories>() && ...); }

static_assert(indexed_data_views<>(kr::description_logic::cnf_grammar::SubstitutionRuleTypes {}));
static_assert(view_aliases<>(kr::description_logic::CategoryTags {}));

}  // namespace

}

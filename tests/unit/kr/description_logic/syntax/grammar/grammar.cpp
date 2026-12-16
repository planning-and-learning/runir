// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/syntax/grammar/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <runir/kr/description_logic/syntax/grammar/repository.hpp>
#include <runir/kr/description_logic/syntax/grammar/grammar_data.hpp>
#include <runir/kr/description_logic/syntax/grammar/grammar_view.hpp>
#include <tyr/formalism/repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::tests::description_logic_grammar_grammar
{

namespace
{

template<typename T, typename Repository>
concept IndexedDataView = std::constructible_from<urd::index<T>, ygg::uint_t> && urd::Identifiable<urd::index<T>> && urd::Identifiable<urd::data<T>>
                          && urd::Identifiable<urd::index_view<T, Repository>> && std::totally_ordered<urd::index<T>> && std::totally_ordered<urd::data<T>>
                          && std::totally_ordered<urd::index_view<T, Repository>> && requires(urd::data<T>& data, const urd::index_view<T, Repository>& view) {
                                 data.index;
                                 data.concept_start;
                                 data.role_start;
                                 data.concept_derivation_rules;
                                 data.role_derivation_rules;
                                 data.domain;
                                 view.index();
                                 view.template start<kr::description_logic::ConceptTag>();
                                 view.template start<kr::description_logic::RoleTag>();
                                 view.template derivation_rules<kr::description_logic::ConceptTag>();
                                 view.template derivation_rules<kr::description_logic::RoleTag>();
                                 view.domain();
                             };

template<typename... Ts>
consteval bool indexed_data_views(boost::mp11::mp_list<Ts...>)
{ return (IndexedDataView<Ts, kr::description_logic::grammar::Repository> && ...); }

static_assert(indexed_data_views<>(kr::description_logic::grammar::GrammarTypes {}));
static_assert(std::same_as<kr::description_logic::grammar::GrammarView, urd::index_view<kr::description_logic::grammar::GrammarTag, kr::description_logic::grammar::Repository>>);
static_assert(std::same_as<kr::description_logic::grammar::GrammarView, urd::index_view<kr::description_logic::grammar::GrammarTag, kr::description_logic::grammar::Repository>>);
static_assert(std::same_as<kr::description_logic::grammar::GrammarView, urd::index_view<kr::description_logic::grammar::GrammarTag, kr::description_logic::grammar::Repository>>);
static_assert(std::same_as<kr::description_logic::grammar::GrammarView, kr::description_logic::grammar::GrammarView>);
static_assert(std::same_as<kr::description_logic::grammar::GrammarView, kr::description_logic::grammar::GrammarView>);
static_assert(std::same_as<kr::description_logic::grammar::GrammarView, kr::description_logic::grammar::GrammarView>);

}  // namespace

}

// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "generation_state.hpp"

#include "runir/kr/description_logic/syntax/cnf_grammar/declarations.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/generate.hpp"
#include "runir/kr/description_logic/declarations.hpp"

#include <cstddef>
#include <optional>
#include <ranges>
#include <tuple>
#include <urd/store.hpp>
#include <yggdrasil/core/chrono.hpp>

namespace runir::kr::description_logic::cnf_grammar::detail
{

GeneratedSentences::GeneratedSentences() = default;

GeneratedSentences::~GeneratedSentences() = default;

template<runir::kr::description_logic::CategoryTag Category>
void GeneratedSentences::add(NonTerminalView<Category> nonterminal, size_t complexity, urd::index<runir::kr::description_logic::Constructor<Category>> constructor)
{ std::get<Sentences<Category>>(m_sentences).insert({ { nonterminal.index(), complexity }, constructor }); }

template<runir::kr::description_logic::CategoryTag Category>
urd::Store<urd::sequence<urd::index<runir::kr::description_logic::Constructor<Category>>>> GeneratedSentences::get(NonTerminalView<Category> nonterminal,
                                                                                                    size_t complexity) const
{
    const auto [first, last] = std::get<Sentences<Category>>(m_sentences).equal_range({ nonterminal.index(), complexity });
    auto result = urd::Store<urd::sequence<urd::index<runir::kr::description_logic::Constructor<Category>>>>();
    for (const auto constructor : std::ranges::subrange(first, last) | std::views::values)
        result.push_back(constructor);
    return result;
}

Timeout::Timeout(const GenerateOptions& options) : m_stopwatch(options.max_time ? std::optional<ygg::CountdownWatch>(*options.max_time) : std::nullopt) {}

bool Timeout::has_finished() const { return m_stopwatch && m_stopwatch->has_finished(); }

template<runir::kr::description_logic::CategoryTag Category>
SeenDenotationsFor<Category>::SeenDenotationsFor(size_t num_states) : vectors(), scratch_indices(), signatures(), constructors(), scratch()
{
    scratch.reserve(num_states);
    scratch_indices.reserve(num_states);
}

template<runir::kr::description_logic::CategoryTag Category>
SeenDenotationsFor<Category>::~SeenDenotationsFor() = default;

SeenDenotations::SeenDenotations(size_t num_states) : values(num_states, num_states) {}

SeenDenotations::~SeenDenotations() = default;

template<runir::kr::description_logic::CategoryTag Category>
SeenDenotationsFor<Category>& SeenDenotations::get() noexcept
{ return std::get<Seen<Category>>(values); }

template struct SeenDenotationsFor<runir::kr::description_logic::ConceptTag>;
template struct SeenDenotationsFor<runir::kr::description_logic::RoleTag>;

template void GeneratedSentences::add<runir::kr::description_logic::ConceptTag>(NonTerminalView<runir::kr::description_logic::ConceptTag>,
                                                                 size_t,
                                                                 urd::index<runir::kr::description_logic::Constructor<runir::kr::description_logic::ConceptTag>>);
template void GeneratedSentences::add<runir::kr::description_logic::RoleTag>(NonTerminalView<runir::kr::description_logic::RoleTag>,
                                                              size_t,
                                                              urd::index<runir::kr::description_logic::Constructor<runir::kr::description_logic::RoleTag>>);

template urd::Store<urd::sequence<urd::index<runir::kr::description_logic::Constructor<runir::kr::description_logic::ConceptTag>>>>
GeneratedSentences::get<runir::kr::description_logic::ConceptTag>(NonTerminalView<runir::kr::description_logic::ConceptTag>, size_t) const;
template urd::Store<urd::sequence<urd::index<runir::kr::description_logic::Constructor<runir::kr::description_logic::RoleTag>>>>
GeneratedSentences::get<runir::kr::description_logic::RoleTag>(NonTerminalView<runir::kr::description_logic::RoleTag>, size_t) const;

template SeenDenotationsFor<runir::kr::description_logic::ConceptTag>& SeenDenotations::get<runir::kr::description_logic::ConceptTag>() noexcept;
template SeenDenotationsFor<runir::kr::description_logic::RoleTag>& SeenDenotations::get<runir::kr::description_logic::RoleTag>() noexcept;

}

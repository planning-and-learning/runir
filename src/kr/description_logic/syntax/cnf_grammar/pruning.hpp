// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_SRC_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_PRUNING_HPP_
#define RUNIR_KR_SRC_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_PRUNING_HPP_

#include "generation_state.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/declarations.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/builder.hpp"
#include "runir/kr/description_logic/semantics/denotation_caches.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/description_logic/semantics/evaluation.hpp"
#include "runir/kr/description_logic/semantics/evaluation_storage.hpp"
#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"

#include <cstddef>
#include <tyr/planning/declarations.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/states/state_view.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>

namespace runir::kr::description_logic::cnf_grammar::detail
{

template<tyr::TaskKind Kind>
class Pruning
{
private:
    const urd::Store<urd::sequence<tyr::planning::StateView<Kind>>>* m_states;
    runir::kr::description_logic::semantics::Builder m_builder;
    runir::kr::description_logic::semantics::DenotationRepository* m_denotation_repository;
    urd::Store<urd::sequence<runir::kr::description_logic::semantics::EvaluationStorage>, urd::stable_refs> m_intermediate_storage;
    urd::Store<urd::sequence<runir::kr::description_logic::semantics::DenotationCaches>> m_denotation_caches;
    SeenDenotations m_seen_denotations;

public:
    Pruning(const urd::Store<urd::sequence<tyr::planning::StateView<Kind>>>& states, runir::kr::description_logic::semantics::DenotationRepository& denotation_repository) :
        m_states(&states),
        m_builder(),
        m_denotation_repository(&denotation_repository),
        m_intermediate_storage(),
        m_denotation_caches(states.size()),
        m_seen_denotations(states.size())
    {
        for (size_t i = 0; i < states.size(); ++i)
            m_intermediate_storage.emplace_back(denotation_repository);
    }

    template<runir::kr::description_logic::CategoryTag Category>
    bool should_prune(NonTerminalView<Category> lhs, runir::kr::description_logic::ConstructorView<Category> constructor)
    {
        auto& seen = m_seen_denotations.template get<Category>();
        if (m_states->empty())
            return !seen.constructors.insert(std::pair(lhs, constructor)).second;

        const auto was_cached = m_denotation_caches.front().find(constructor.is_static(), constructor).has_value();
        seen.scratch.clear();

        for (size_t i = 0; i < m_states->size(); ++i)
        {
            auto context = runir::kr::description_logic::semantics::StateEvaluationContext<Kind>((*m_states)[i].unpack(),
                                                                                  m_builder,
                                                                                  m_denotation_caches[i],
                                                                                  *m_denotation_repository,
                                                                                  m_intermediate_storage[i]);
            // Roots share one canonical repository across example states; their
            // intermediate results remain in the per-state reusable storage.
            seen.scratch.push_back(runir::kr::description_logic::semantics::evaluate<Kind>(constructor, context));
        }

        seen.scratch_indices.clear();
        for (const auto& denotation : seen.scratch)
            seen.scratch_indices.push_back(denotation.index());
        const auto vector = seen.vectors.insert(seen.scratch_indices).first.value;
        const auto is_novel = seen.signatures.insert(std::pair(lhs, vector)).second;

        if (!is_novel && !was_cached)
            for (auto& caches : m_denotation_caches)
                caches.erase(constructor.is_static(), constructor);

        return !is_novel;
    }
};

}

#endif

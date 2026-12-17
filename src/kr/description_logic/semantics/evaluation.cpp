// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/semantics/evaluation.hpp"

#include "runir/kr/description_logic/syntax/datas.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/description_logic/semantics/evaluation_impl.hpp"
#include "runir/kr/description_logic/semantics/incremental/evaluation_impl.hpp"
#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"

#include <boost/mp11/algorithm.hpp>
#include <boost/preprocessor/repetition/repeat.hpp>
#include <boost/preprocessor/tuple/elem.hpp>
#include <cstddef>
#include <runir/kr/relational/syntax/repository.hpp>

namespace runir::kr::description_logic::semantics
{
namespace
{
/// The I-th type of a list of category tags.
template<typename Categories, std::size_t I>
using At = boost::mp11::mp_at_c<Categories, I>;
}

static_assert(boost::mp11::mp_size<CategoryTags>::value == 2, "the instantiations below cover the 2 CategoryTags");
static_assert(boost::mp11::mp_size<ConceptOrRoleTags>::value == 2, "the instantiations below cover the 2 ConceptOrRoleTags");

/// evaluate for the I-th category of CategoryTags; ARGS = (task kind, evaluation context).
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): it expands to explicit instantiations, declarations, which no function gives
#define RUNIR_EVALUATE_AT(z, I, ARGS)                                                                                                  \
    template auto evaluate<BOOST_PP_TUPLE_ELEM(2, 0, ARGS)>(ConstructorView<At<CategoryTags, (I)>>, BOOST_PP_TUPLE_ELEM(2, 1, ARGS) &) \
        -> DenotationView<At<CategoryTags, (I)>>;
/// evaluate for every category and for queries.
// NOLINTBEGIN(cppcoreguidelines-macro-usage,bugprone-macro-parentheses): it expands to explicit instantiations, declarations, which no
// function gives; Context is a type, which takes no parentheses
#define RUNIR_EVALUATE(Kind, Context)                      \
    BOOST_PP_REPEAT(2, RUNIR_EVALUATE_AT, (Kind, Context)) \
// NOLINTEND(cppcoreguidelines-macro-usage,bugprone-macro-parentheses)

RUNIR_EVALUATE(tyr::GroundTag, StateEvaluationContext<tyr::GroundTag>)
RUNIR_EVALUATE(tyr::LiftedTag, StateEvaluationContext<tyr::LiftedTag>)

}  // namespace runir::kr::description_logic::semantics

namespace runir::kr::description_logic::semantics::incremental
{

/// EvaluationGraph's members for the I-th category of CategoryTags (prepare, index, result), of ConceptOrRoleTags
/// (change, cardinality); Kind: the task kind.
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): it expands to explicit instantiations, declarations, which no function gives
#define RUNIR_EVALUATION_GRAPH_AT(z, I, Kind)                                                                                                          \
    template EvaluationIndex<At<CategoryTags, (I)>> EvaluationGraph<Kind>::prepare<At<CategoryTags, (I)>>(ConstructorView<At<CategoryTags, (I)>>);     \
    template EvaluationIndex<At<CategoryTags, (I)>> EvaluationGraph<Kind>::index<At<CategoryTags, (I)>>(ConstructorView<At<CategoryTags, (I)>>) const; \
    template DenotationBuilderView<At<CategoryTags, (I)>> EvaluationGraph<Kind>::result<At<CategoryTags, (I)>>(EvaluationIndex<At<CategoryTags, (I)>>) const;
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): it expands to explicit instantiations, declarations, which no function gives
#define RUNIR_CONCEPT_OR_ROLE_AT(z, I, Kind)                                                                               \
    template const features::incremental::Delta<At<ConceptOrRoleTags, (I)>>& EvaluationGraph<Kind>::change<At<ConceptOrRoleTags, (I)>>( \
        EvaluationIndex<At<ConceptOrRoleTags, (I)>>) const;                                                                \
    template size_t EvaluationGraph<Kind>::cardinality<At<ConceptOrRoleTags, (I)>>(EvaluationIndex<At<ConceptOrRoleTags, (I)>>) const;
/// The evaluation classes of a task kind, their members per category, and demand over registered and builder states.
// NOLINTBEGIN(cppcoreguidelines-macro-usage,bugprone-macro-parentheses): it expands to explicit instantiations, declarations, which no
// function gives; Kind is a type, which takes no parentheses
#define RUNIR_INCREMENTAL_EVALUATION(Kind)                                                                            \
    template class EvaluationGraph<Kind>;                                                                             \
    template class IncrementalEvaluation<Kind>;                                                                       \
    BOOST_PP_REPEAT(2, RUNIR_EVALUATION_GRAPH_AT, Kind)                                                               \
    BOOST_PP_REPEAT(2, RUNIR_CONCEPT_OR_ROLE_AT, Kind)                                                                \
    template void IncrementalEvaluation<Kind>::demand<StateEvaluationContext<Kind>>(ygg::uint_t,                      \
                                                                                    StateEvaluationContext<Kind>&,    \
                                                                                    const StateDelta*,                     \
                                                                                    runir::kr::relational::Workspace*);
// NOLINTEND(cppcoreguidelines-macro-usage,bugprone-macro-parentheses)

RUNIR_INCREMENTAL_EVALUATION(tyr::GroundTag)
RUNIR_INCREMENTAL_EVALUATION(tyr::LiftedTag)

}  // namespace runir::kr::description_logic::semantics::incremental

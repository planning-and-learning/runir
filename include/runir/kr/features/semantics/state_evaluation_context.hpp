// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_STATE_EVALUATION_CONTEXT_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_STATE_EVALUATION_CONTEXT_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/languages.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <urd/elements/view.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/core/config.hpp>
#include <tuple>
#include <type_traits>
#include <boost/mp11.hpp>
#include <tyr/declarations.hpp>
#include <utility>

namespace runir::kr::features
{

/// A state's evaluation context in every feature language: one context per language of FeatureLanguages, in their
/// order (ModuleEvaluation makes them). A feature evaluates in the context of its concrete feature's language.
/// The stratum of each feature a ModuleEvaluation evaluates, per category by feature index. A feature's stratum is the
/// highest of the features bound to its inputs, plus one where a bound feature's language does not come before its own
/// in FeatureLanguages: within a stratum the languages are entered in that order, each after the strata below.
class FeatureStrata
{
    template<typename Category>
    using Strata = urd::Store<urd::sequence<std::size_t>>;

    boost::mp11::mp_apply<std::tuple, boost::mp11::mp_transform<Strata, FeatureCategories>> m_strata;
    std::size_t m_count = 1;

public:
    template<typename Category>
    void assign(urd::index<Feature<Category>> feature, std::size_t stratum)
    {
        auto& strata = std::get<boost::mp11::mp_find<FeatureCategories, Category>::value>(m_strata);
        const auto position = static_cast<std::size_t>(static_cast<ygg::uint_t>(feature.value));
        if (position >= strata.size())
            strata.resize(position + 1);
        strata[position] = stratum;
        m_count = std::max(m_count, stratum + 1);
    }

    /// The stratum of a feature that was assigned one; any other throws.
    template<typename Category>
    [[nodiscard]] std::size_t of(urd::index<Feature<Category>> feature) const
    {
        const auto& strata = std::get<boost::mp11::mp_find<FeatureCategories, Category>::value>(m_strata);
        const auto position = static_cast<std::size_t>(static_cast<ygg::uint_t>(feature.value));
        if (position >= strata.size())
            throw std::logic_error("FeatureStrata: a feature outside the evaluation's roots.");
        return strata[position];
    }

    /// The number of strata: one more than the highest assigned.
    [[nodiscard]] std::size_t count() const noexcept { return m_count; }
};

/// A state's contexts, one per feature language and stratum. Made from one context per language, it has one stratum:
/// every feature evaluates in it (full evaluation binds a feature's inputs as it reads them).
template<tyr::TaskKind Kind, typename... Contexts>
class StateContext
{
    static_assert(sizeof...(Contexts) == boost::mp11::mp_size<FeatureLanguages>::value);

    std::tuple<urd::Store<urd::sequence<Contexts>>...> m_contexts;
    const FeatureStrata* m_strata = nullptr;

public:
    explicit StateContext(Contexts... contexts) { std::apply([&](auto&... stores) { (stores.push_back(std::move(contexts)), ...); }, m_contexts); }
    /// Move-only: a language's context may own scratch values (the indexicals' register relations).
    StateContext(const StateContext&) = delete;
    StateContext& operator=(const StateContext&) = delete;
    StateContext(StateContext&&) = default;
    StateContext& operator=(StateContext&&) = default;

    /// Its features' strata, for a context of more than one stratum (borrowed from its ModuleEvaluation).
    void stratify(const FeatureStrata& strata) noexcept { m_strata = &strata; }

    /// A context of the language at `Position` in a further stratum (they are added in order).
    template<std::size_t Position, typename Context>
    void push(Context context)
    { std::get<Position>(m_contexts).push_back(std::move(context)); }

    /// The number of strata whose context of the language at `Position` is made.
    template<std::size_t Position>
    [[nodiscard]] std::size_t made() const noexcept
    { return std::get<Position>(m_contexts).size(); }

    /// The stratum a feature evaluates in.
    template<typename Category, typename C>
    [[nodiscard]] std::size_t stratum(urd::index_view<Feature<Category>, C> feature) const
    { return m_strata == nullptr ? 0 : m_strata->of(feature.index()); }

    /// The context of the language at `Position` in FeatureLanguages, in a stratum.
    template<std::size_t Position>
    auto& language_context(std::size_t stratum = 0)
    {
        auto& contexts = std::get<Position>(m_contexts);
        if (stratum >= contexts.size())
            throw std::logic_error("StateContext: a feature of a stratum whose context is not made yet.");
        return contexts[stratum];
    }
};

template<typename Context, typename Kind>
struct IsStateContext : std::false_type
{
};

template<tyr::TaskKind Kind, typename... Contexts>
struct IsStateContext<StateContext<Kind, Contexts...>, Kind> : std::true_type
{
};

/// A state's evaluation context of task kind Kind (read through a reference or not).
template<typename Context, typename Kind>
concept StateEvaluationContextConcept = IsStateContext<std::remove_cvref_t<Context>, Kind>::value && !std::is_const_v<std::remove_reference_t<Context>>;

}  // namespace runir::kr::features

#endif

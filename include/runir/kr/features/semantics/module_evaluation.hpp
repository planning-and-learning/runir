// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_MODULE_EVALUATION_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_MODULE_EVALUATION_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/languages.hpp"
#include "runir/kr/features/languages_semantics.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/evaluation.hpp"
#include "runir/kr/features/semantics/state_evaluation_context.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/task_context.hpp"

#include <algorithm>
#include <boost/mp11.hpp>
#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <tuple>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace runir::kr::features
{

/// The position in FeatureLanguages of a feature's language.
template<typename Category, typename C>
std::size_t language_position_of(urd::index_view<Feature<Category>, C> feature)
{ return std::visit([](auto concrete) { return language_position<typename decltype(concrete)::value_type>; }, feature.variant()); }

/// The stratum of a feature: the highest of the features bound to its inputs, plus one where a bound feature's
/// language does not come before its own in FeatureLanguages.
// ponytail: recomputed per call, no memo; feature graphs are shallow and this runs only when evaluations are built.
template<typename Category, typename C>
std::size_t stratum_of(urd::index_view<Feature<Category>, C> feature)
{
    const auto position = language_position_of(feature);
    auto result = std::size_t { 0 };
    std::visit(
        [&](auto concrete)
        {
            for_each_input(concrete,
                           [&](auto input)
                           {
                               const auto bound = input.feature();
                               result = std::max(result, stratum_of(bound) + (language_position_of(bound) < position ? 0 : 1));
                           });
        },
        feature.variant());
    return result;
}

/// The evaluation of features over states: one evaluation per feature language and stratum, each over the roots of its
/// language in its stratum, and the state contexts that combine theirs (StateContext). A stratum's languages are
/// entered in FeatureLanguages order, after the strata below: a feature's inputs are bound to features evaluated
/// before it.
template<tyr::TaskKind Kind, EvaluationModeTag Mode, typename Languages = FeatureLanguages>
class ModuleEvaluation;

template<tyr::TaskKind Kind, EvaluationModeTag Mode, typename... Languages>
class ModuleEvaluation<Kind, Mode, boost::mp11::mp_list<Languages...>>
{
    template<typename Language>
    using LanguageEvaluation = typename Language::template Evaluation<Kind, Mode>;

    template<std::size_t Position>
    using LanguageAt = boost::mp11::mp_at_c<boost::mp11::mp_list<Languages...>, Position>;

public:
    /// A root of a language, with the stratum it evaluates in.
    template<typename Root>
    struct StratumRoot
    {
        std::size_t stratum;
        Root root;
    };

    /// The roots of features, one store per language; a feature's bound features are roots too.
    using Roots = std::tuple<urd::Store<urd::sequence<StratumRoot<typename LanguageEvaluation<Languages>::Root>>>...>;

private:
    template<typename Category, typename C>
    static void add_root(Roots& roots, urd::index_view<Feature<Category>, C> feature)
    {
        const auto stratum = stratum_of(feature);
        std::visit(
            [&](auto concrete)
            {
                constexpr auto position = language_position<typename decltype(concrete)::value_type>;
                std::get<position>(roots).push_back({ stratum, LanguageEvaluation<LanguageAt<position>>::root(concrete) });
                for_each_input(concrete, [&](auto input) { add_root(roots, input.feature()); });
            },
            feature.variant());
    }

public:
    /// Each feature's root, in its concrete feature's language and stratum, and those of the features bound to its
    /// inputs.
    template<typename... Features>
    static Roots make_roots(const Features&... features)
    {
        auto roots = Roots {};
        const auto append = [&](const auto& range)
        {
            for (const auto feature : range)
                add_root(roots, feature);
        };
        (append(features), ...);
        return roots;
    }

private:
    template<typename Language>
    using Evaluations = urd::Store<urd::sequence<std::unique_ptr<LanguageEvaluation<Language>>>>;

    std::tuple<Evaluations<Languages>...> m_evaluations;
    FeatureStrata m_strata;

    template<typename Category, typename C>
    void assign_stratum(urd::index_view<Feature<Category>, C> feature)
    {
        m_strata.assign(feature.index(), stratum_of(feature));
        std::visit([&](auto concrete) { for_each_input(concrete, [&](auto input) { assign_stratum(input.feature()); }); }, feature.variant());
    }

    /// The roots of a language in one stratum.
    template<std::size_t Position>
    static auto stratum_roots(const Roots& roots, std::size_t stratum)
    {
        auto result = urd::Store<urd::sequence<typename LanguageEvaluation<LanguageAt<Position>>::Root>> {};
        for (const auto& root : std::get<Position>(roots))
            if (root.stratum == stratum)
                result.push_back(root.root);
        return result;
    }

    template<std::size_t Position>
    auto& evaluation(std::size_t stratum) noexcept
    { return *std::get<Position>(m_evaluations)[stratum]; }

    template<typename F>
    void for_each_evaluation(const F& f)
    {
        std::apply(
            [&](auto&... evaluations)
            {
                const auto each = [&](auto& stratum_evaluations)
                {
                    for (auto& evaluation : stratum_evaluations)
                        f(*evaluation);
                };
                (each(evaluations), ...);
            },
            m_evaluations);
    }

public:
    /// Over the features of `features` (each a range of feature views, of any category).
    template<typename... Features>
    explicit ModuleEvaluation(runir::kr::TaskContext<Kind>& task_context, const Features&... features)
    {
        const auto assign = [&](const auto& range)
        {
            for (const auto feature : range)
                assign_stratum(feature);
        };
        (assign(features), ...);
        const auto roots = make_roots(features...);
        boost::mp11::mp_for_each<boost::mp11::mp_iota_c<sizeof...(Languages)>>(
            [&](auto position)
            {
                for (std::size_t stratum = 0; stratum < m_strata.count(); ++stratum)
                {
                    const auto language_roots = stratum_roots<position>(roots, stratum);
                    std::get<position>(m_evaluations)
                        .push_back(std::make_unique<LanguageEvaluation<LanguageAt<position>>>(task_context, language_roots));
                }
            });
    }

    ModuleEvaluation(const ModuleEvaluation&) = delete;
    ModuleEvaluation& operator=(const ModuleEvaluation&) = delete;
    ModuleEvaluation(ModuleEvaluation&&) = delete;
    ModuleEvaluation& operator=(ModuleEvaluation&&) = delete;
    ~ModuleEvaluation() = default;

    /// The evaluation of a language of FeatureLanguages, in a stratum.
    template<typename Language>
    auto& language(std::size_t stratum = 0) noexcept
    { return evaluation<boost::mp11::mp_find<boost::mp11::mp_list<Languages...>, Language>::value>(stratum); }

    void reset_source() noexcept
    { for_each_evaluation([](auto& evaluation) { evaluation.reset_source(); }); }

    void reset_target() noexcept
    { for_each_evaluation([](auto& evaluation) { evaluation.reset_target(); }); }

    void invalidate() noexcept
    { for_each_evaluation([](auto& evaluation) { evaluation.invalidate(); }); }

    /// The features whose inputs contexts bind from now on (a module's: make_roots of its features); the inputs of
    /// any other feature stay unbound.
    void select(const Roots& roots)
    {
        boost::mp11::mp_for_each<boost::mp11::mp_iota_c<sizeof...(Languages)>>(
            [&](auto position)
            {
                for (std::size_t stratum = 0; stratum < m_strata.count(); ++stratum)
                {
                    const auto language_roots = stratum_roots<position>(roots, stratum);
                    evaluation<position>(stratum).select(language_roots);
                }
            });
    }

private:
    /// Binds the inputs a language's contexts read when made (its evaluation's for_each_context_input), afresh, where the kind of
    /// context made next reads them (`inputs(evaluation, input)`: its source_inputs(), target_inputs() or call_inputs(); a
    /// language whose contexts read no inputs is never asked), each unbound one by `bind_input(input, target)`.
    template<typename Evaluation, typename Inputs, typename BindInput>
    static void bind_context_inputs(Evaluation& evaluation, const Inputs& inputs, const BindInput& bind_input)
    {
        // The inputs a context reads when made depend on what it is made over (a module's arguments and registers),
        // not only on the state: each context binds them afresh.
        auto cleared = false;
        evaluation.for_each_context_input(
            [&](auto input)
            {
                auto& target = inputs(evaluation, input);
                if (!std::exchange(cleared, true))
                    target.inputs().clear();
                if (!bound(input, target))
                    bind_input(input, target);
            });
    }

    /// Stratum 0's contexts, made language by language in FeatureLanguages order: `inputs(evaluation)` is the store a
    /// language's next context reads its inputs from, `make(evaluation)` makes it, once the inputs its contexts read
    /// are bound, their features evaluated in the contexts of the languages before it.
    template<std::size_t Position = 0, typename Inputs, typename Make, typename... Made>
    auto make_first_stratum(const Inputs& inputs, const Make& make, Made... made)
    {
        if constexpr (Position == sizeof...(Languages))
            return StateContext<Kind, Made...>(std::move(made)...);
        else
        {
            auto made_tuple = std::tie(made...);
            auto& language = evaluation<Position>(0);
            bind_context_inputs(language,
                                inputs,
                                [&](auto input, auto& store)
                                {
                                    std::visit(
                                        [&](auto concrete)
                                        {
                                            constexpr auto position = language_position<typename decltype(concrete)::value_type>;
                                            if constexpr (position < Position)
                                            {
                                                auto& context = std::get<position>(made_tuple);
                                                bind_input(input, evaluate<Kind>(concrete, context), change<Kind>(concrete, context), store);
                                            }
                                            else
                                                throw std::logic_error("ModuleEvaluation: an input is bound to a feature not evaluated before its own.");
                                        },
                                        input.feature().variant());
                                });
            auto next = make(language);
            return make_first_stratum<Position + 1>(inputs, make, std::move(made)..., std::move(next));
        }
    }

    /// A state's contexts: stratum 0's, then each further stratum's, language by language, the inputs its contexts read
    /// bound to features evaluated in the contexts made before.
    template<typename Inputs, typename Make>
    auto make_context(const Inputs& inputs, const Make& make)
    {
        auto context = make_first_stratum(inputs, make);
        if (m_strata.count() == 1)
            return context;
        context.stratify(m_strata);
        for (std::size_t stratum = 1; stratum < m_strata.count(); ++stratum)
            boost::mp11::mp_for_each<boost::mp11::mp_iota_c<sizeof...(Languages)>>(
                [&](auto position)
                {
                    auto& language = evaluation<position>(stratum);
                    const auto check = [&](auto feature)
                    {
                        const auto bound_stratum = context.stratum(feature);
                        if (bound_stratum > stratum || (bound_stratum == stratum && language_position_of(feature) >= position))
                            throw std::logic_error("ModuleEvaluation: an input is bound to a feature not evaluated before its own.");
                    };
                    bind_context_inputs(language,
                                        inputs,
                                        [&](auto input, auto& store)
                                        {
                                            const auto feature = input.feature();
                                            check(feature);
                                            bind_input(input, evaluate<Kind>(feature, context), change<Kind>(feature, context), store);
                                        });
                    context.template push<position>(make(language));
                });
        return context;
    }

public:
    /// A source state's context, from what every language reads of it (its planning state, and a module's arguments
    /// and registers where it has them).
    template<typename... Inputs>
    auto make_source_context(runir::kr::TaskContext<Kind>& task_context, const Inputs&... inputs)
    {
        return make_context([](auto& evaluation, auto /*input*/) -> auto& { return evaluation.source_inputs(); },
                            [&](auto& evaluation) { return evaluation.make_source_context(task_context, inputs...); });
    }

    template<typename... Inputs>
    auto make_target_context(runir::kr::TaskContext<Kind>& task_context, const Inputs&... inputs)
    {
        return make_context([](auto& evaluation, auto /*input*/) -> auto& { return evaluation.target_inputs(); },
                            [&](auto& evaluation) { return evaluation.make_target_context(task_context, inputs...); });
    }

    /// A caller's context for a call's arguments (their roots enter task storage), every call's from scratch.
    template<typename... Inputs>
    auto make_call_context(runir::kr::TaskContext<Kind>& task_context, const Inputs&... inputs)
    {
        for_each_evaluation([](auto& evaluation) { evaluation.reset_call(); });
        return make_context([](auto& evaluation, auto /*input*/) -> auto& { return evaluation.call_inputs(); },
                            [&](auto& evaluation) { return evaluation.make_call_context(task_context, inputs...); });
    }
};

}  // namespace runir::kr::features

#endif

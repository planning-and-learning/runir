// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_DECLARATIONS_HPP_
#define RUNIR_KR_POLICY_DECLARATIONS_HPP_

#include "runir/kr/declarations.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/declarations.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/languages.hpp"
#include "runir/kr/classifier/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <cstdint>
#include <memory>
#include <string_view>
#include <tyr/planning/declarations.hpp>
#include <type_traits>
#include <urd/elements/concepts.hpp>
#include <urd/elements/flat_containers_decl.hpp>
#include <urd/elements/out_of_line.hpp>
#include <urd/store_decl.hpp>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::kr::policy
{

// Observations of features in conditions and effects

struct Positive
{
    static constexpr auto name = "Positive";
    static constexpr auto keyword = "positive";
};

struct Negative
{
    static constexpr auto name = "Negative";
    static constexpr auto keyword = "negative";
};

struct EqualZero
{
    static constexpr auto name = "EqualZero";
    static constexpr auto keyword = "equal_zero";
};

struct GreaterZero
{
    static constexpr auto name = "GreaterZero";
    static constexpr auto keyword = "greater_zero";
};

struct Increases
{
    static constexpr auto name = "Increases";
    static constexpr auto keyword = "increases";
};

struct Decreases
{
    static constexpr auto name = "Decreases";
    static constexpr auto keyword = "decreases";
};

struct Unchanged
{
    static constexpr auto name = "Unchanged";
    static constexpr auto keyword = "unchanged";
};

struct Unconstrained
{
    static constexpr auto name = "Unconstrained";
    static constexpr auto keyword = "unconstrained";
};

template<typename Observation, typename Feature>
concept ConditionObservationTag =
    (std::same_as<Feature, runir::kr::features::BooleanTag> && (std::same_as<Observation, Positive> || std::same_as<Observation, Negative>) )
    || (std::same_as<Feature, runir::kr::features::NumericalTag> && (std::same_as<Observation, EqualZero> || std::same_as<Observation, GreaterZero>) );

template<typename Observation, typename Feature>
concept EffectObservationTag = (std::same_as<Feature, runir::kr::features::BooleanTag>
                                && (std::same_as<Observation, Positive> || std::same_as<Observation, Negative> || std::same_as<Observation, Unchanged>) )
                               || (std::same_as<Feature, runir::kr::features::NumericalTag>
                                   && (std::same_as<Observation, Increases> || std::same_as<Observation, Decreases> || std::same_as<Observation, Unchanged>) );


// Conditions and effects (features: runir/kr/features/declarations.hpp)

template<typename FeatureTag, typename ObservationTag>
struct ConcreteCondition
{
    static constexpr std::string_view name = urd::joined_name<"ConcreteCondition", FeatureTag::name, ObservationTag::name>;
    using storage = urd::interned;
};

template<typename FeatureTag, typename ObservationTag>
struct ConcreteEffect
{
    static constexpr std::string_view name = urd::joined_name<"ConcreteEffect", FeatureTag::name, ObservationTag::name>;
    using storage = urd::interned;
};

using ConditionTypes = boost::mp11::mp_list<ConcreteCondition<runir::kr::features::BooleanTag, runir::kr::policy::Positive>,
                                            ConcreteCondition<runir::kr::features::BooleanTag, runir::kr::policy::Negative>,
                                            ConcreteCondition<runir::kr::features::NumericalTag, runir::kr::policy::EqualZero>,
                                            ConcreteCondition<runir::kr::features::NumericalTag, runir::kr::policy::GreaterZero>>;

using EffectTypes = boost::mp11::mp_list<ConcreteEffect<runir::kr::features::BooleanTag, runir::kr::policy::Positive>,
                                         ConcreteEffect<runir::kr::features::BooleanTag, runir::kr::policy::Negative>,
                                         ConcreteEffect<runir::kr::features::BooleanTag, runir::kr::policy::Unchanged>,
                                         ConcreteEffect<runir::kr::features::NumericalTag, runir::kr::policy::Increases>,
                                         ConcreteEffect<runir::kr::features::NumericalTag, runir::kr::policy::Decreases>,
                                         ConcreteEffect<runir::kr::features::NumericalTag, runir::kr::policy::Unchanged>>;

using CoreTypes = boost::mp11::mp_append<ConditionTypes, EffectTypes>;

/// A condition or effect: one of the concrete records. Stored as it is, not interned.
using ConditionVariant = urd::index_variant<ConditionTypes>;
using ConditionList = urd::Store<urd::sequence<ConditionVariant>, urd::flat>;
using EffectVariant = urd::index_variant<EffectTypes>;
using EffectList = urd::Store<urd::sequence<EffectVariant>, urd::flat>;

// Repositories


/// Whether R is a repository of records that names their types (Repository): what the record optimizer and collector
/// walk (optimization.hpp).
template<typename R>
concept RecordRepository = requires { typename R::RepositoryTypes; };

/// A task's records of a program's control that hold no planning state (activations, frames, histories), whatever the
/// task's kind; its execution repository refers into it (execution_declarations.hpp).
class ControlRepository;
using ControlRepositoryPtr = std::shared_ptr<ControlRepository>;

template<tyr::TaskKind Kind>
class ExecutionRepository;

template<tyr::TaskKind Kind>
using ExecutionRepositoryPtr = std::shared_ptr<ExecutionRepository<Kind>>;

// Programs: modules over memory states, executed on program states.

/// Whether a rule (its view) leads to a target memory state. Every rule does but the guards (Backtrack, below).
template<typename RuleView>
inline constexpr bool transition_rule = true;

/// A named rule of one of the rule kinds (ConcreteRuleTypes, below): what a module lists.
struct RuleVariant
{
    static constexpr auto name = "RuleVariant";
    using storage = urd::interned;
};

struct MemoryState
{
    static constexpr auto name = "MemoryState";
    using storage = urd::interned;
};

struct ModuleSymbol
{
    static constexpr auto name = "ModuleSymbol";
    using storage = urd::interned;
};

/// The labels of its proof graphs' vertices and edges (records: data<...>, the graph's elements).
template<tyr::TaskKind Kind>
struct ProgramProofVertexLabel
{
    static constexpr std::string_view name = urd::joined_name<"ProgramProofVertexLabel", Kind::name>;
    using storage = urd::interned;
};

struct ProgramProofEdgeLabel
{
    static constexpr auto name = "ProgramProofEdgeLabel";
    using storage = urd::interned;
};


struct OrderTerm
{
    using storage = urd::interned;
    static constexpr auto name = "OrderTerm";
};

enum class OrderDirection : std::uint8_t
{
    MIN,
    MAX,
};

/// Its name as a program writes it: what it is formatted and serialized as.
constexpr std::string_view to_string(OrderDirection direction) noexcept { return direction == OrderDirection::MIN ? "min" : "max"; }

// Indexical rules (docs/concept-policies.rst)

/// A concept rule's test of an object's membership in a concept feature in the source state.
struct XCondition
{
    using storage = urd::interned;
    static constexpr auto name = "XCondition";
};

/// A concept rule's test of a change of an object's membership in a concept feature across the transition.
struct XEffect
{
    using storage = urd::interned;
    static constexpr auto name = "XEffect";
};

/// `(:prec before after)` of a module's `:reset-spo`: a change of `after` clears `before`'s history.
struct ResetPair
{
    using storage = urd::interned;
    static constexpr auto name = "ResetPair";
};

enum class ConditionOperation : std::uint8_t
{
    BELONGS,
    NOT_BELONGS
};

enum class EffectOperation : std::uint8_t
{
    ENTER,
    EXIT
};

constexpr std::string_view to_string(ConditionOperation operation) noexcept { return operation == ConditionOperation::BELONGS ? "belongs" : "not-belongs"; }

constexpr std::string_view to_string(EffectOperation operation) noexcept { return operation == EffectOperation::ENTER ? "enter" : "exit"; }

// Rules

/// A policy rule: exactly one planning transition (s, s') whose source satisfies its conditions and whose pair
/// satisfies its effects (none: any transition).
struct PolicyTag
{
    static constexpr auto name = "Policy";
    static constexpr auto keyword = "policy";
};

/// A control rule: a memory move without a planning step, where its conditions hold.
struct ControlTag
{
    static constexpr auto name = "Control";
    static constexpr auto keyword = "control";
};

/// A load rule: one successor per tuple of a relation feature, the tuple bound to a register of its arity.
struct LoadTag
{
    static constexpr auto name = "Load";
    static constexpr auto keyword = "load";
};

/// A choose rule: a choice among the tuples of a relation feature, the chosen one bound to a register of its arity.
struct ChooseTag
{
    static constexpr auto name = "Choose";
    static constexpr auto keyword = "choose";
};

struct DoTag
{
    static constexpr auto name = "Do";
    static constexpr auto keyword = "do";
};

struct ActionTag
{
    static constexpr auto name = "Action";
    static constexpr auto keyword = "action";
};

struct CallTag
{
    static constexpr auto name = "Call";
    static constexpr auto keyword = "call";
};

struct BacktrackTag
{
    static constexpr auto name = "Backtrack";
    static constexpr auto keyword = "backtrack";
};

/// A concept rule: one planning transition by an action schema, its original parameters bound by position, with
/// membership tests (`:xconditions`, `:xeffects`) and history admission (docs/concept-policies.rst).
struct CruleTag
{
    static constexpr auto name = "Crule";
    static constexpr auto keyword = "crule";
};

template<typename T>
concept BindingRuleKind = std::same_as<T, LoadTag> || std::same_as<T, ChooseTag>;

template<typename T>
concept RuleKind = BindingRuleKind<T> || std::same_as<T, PolicyTag> || std::same_as<T, ControlTag> || std::same_as<T, DoTag> || std::same_as<T, CallTag>
                   || std::same_as<T, ActionTag> || std::same_as<T, BacktrackTag> || std::same_as<T, CruleTag>;

/// A rule that leads to a target memory state: every rule but a Backtrack guard, which has none (docs/proof-search.rst).
template<typename T>
concept TransitionRuleKind = RuleKind<T> && !std::same_as<T, BacktrackTag>;

/// A rule with effects: the binding rules, Policy, Do, Action, Call (from the call to the return) and Crule.
template<typename T>
concept EffectRuleKind = BindingRuleKind<T> || std::same_as<T, PolicyTag> || std::same_as<T, DoTag> || std::same_as<T, ActionTag>
                         || std::same_as<T, CallTag> || std::same_as<T, CruleTag>;

template<RuleKind Kind>
struct Rule
{
    static constexpr std::string_view name = urd::joined_name<"Rule", Kind::name>;
    using storage = urd::interned;
};

struct Module
{
    using storage = urd::interned;
    static constexpr auto name = "Module";
};

struct Program
{
    using storage = urd::interned;
    static constexpr auto name = "Program";
};

using ConcreteRuleTypes =
    boost::mp11::mp_transform<Rule, boost::mp11::mp_list<LoadTag, PolicyTag, ControlTag, DoTag, CallTag, ChooseTag, ActionTag, BacktrackTag, CruleTag>>;
using RuleTypes = boost::mp11::mp_append<boost::mp11::mp_list<RuleVariant>, ConcreteRuleTypes>;
/// A call rule's argument: a feature of any category.
using CallArgument =
    urd::index_variant<boost::mp11::mp_transform<runir::kr::features::Feature, runir::kr::features::FeatureCategories>>;
using ProgramTypes = boost::mp11::mp_list<MemoryState, ModuleSymbol, Module, Program, OrderTerm>;
using IndexicalTypes = boost::mp11::mp_list<XCondition, XEffect>;
/// Its kinds: the policy language's, and the unsolvability classifiers' (classifier/declarations.hpp).
using RepositoryTypes =
    boost::mp11::mp_append<CoreTypes, RuleTypes, ProgramTypes, IndexicalTypes, runir::kr::classifier::ClassifierTypes>;
/// The policy language's records (repository.hpp).
class Repository;
using RepositoryPtr = std::shared_ptr<Repository>;

template<typename FeatureTag>
using FeatureView = urd::index_view<runir::kr::features::Feature<FeatureTag>, runir::kr::features::Repository>;

using RegisterView = urd::index_view<runir::kr::indexicals::Register, runir::kr::indexicals::Repository>;
using OrderTermView = urd::index_view<OrderTerm, Repository>;
using MemoryStateView = urd::index_view<MemoryState, Repository>;
using ModuleSymbolView = urd::index_view<ModuleSymbol, Repository>;
using ModuleView = urd::index_view<Module, Repository>;
using ProgramView = urd::index_view<Program, Repository>;
using XConditionView = urd::index_view<XCondition, Repository>;
using XEffectView = urd::index_view<XEffect, Repository>;
using ResetPairView = urd::borrowed_view<ResetPair, Repository>;
using RuleVariantView = urd::index_view<RuleVariant, Repository>;

template<RuleKind Kind>
using RuleView = urd::index_view<Rule<Kind>, Repository>;

/// The kind of a rule, or of its view.
template<typename T>
struct rule_kind;

template<RuleKind Kind>
struct rule_kind<Rule<Kind>>
{
    using type = Kind;
};

template<RuleKind Kind, typename C>
struct rule_kind<urd::index_view<Rule<Kind>, C>>
{
    using type = Kind;
};

template<typename T>
using rule_kind_t = typename rule_kind<std::remove_cvref_t<T>>::type;

template<typename R>
concept LoadRuleView = std::same_as<R, RuleView<LoadTag>>;

template<typename R>
concept ChooseRuleView = std::same_as<R, RuleView<ChooseTag>>;

template<typename R>
concept BindingRuleView = LoadRuleView<R> || ChooseRuleView<R>;

/// The guards: a Backtrack rule leads to no target memory state.
template<RuleKind Kind, typename C>
inline constexpr bool transition_rule<urd::index_view<Rule<Kind>, C>> = TransitionRuleKind<Kind>;


using BooleanFeatureView = urd::index_view<runir::kr::features::Feature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>;
using NumericalFeatureView = urd::index_view<runir::kr::features::Feature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>;
using RelationFeatureView = urd::index_view<runir::kr::features::Feature<runir::kr::features::RelationTag>, runir::kr::features::Repository>;

}  // namespace runir::kr::policy

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/policy/formatter_{0,1}.cpp: a source writing or comparing a record calls them instead of compiling them for every record
/// below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::policy::Repository>
{
    using kinds = runir::kr::policy::RepositoryTypes;
};

/// A proof graph's edge: rule=symbol, or rule=<none>.
template<>
struct fmt::formatter<urd::data<runir::kr::policy::ProgramProofEdgeLabel>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::data<runir::kr::policy::ProgramProofEdgeLabel>& value, fmt::format_context& context) const;
};

/// An order direction: min or max.
template<>
struct fmt::formatter<runir::kr::policy::OrderDirection> : ygg::without_format_spec
{
    fmt::format_context::iterator format(runir::kr::policy::OrderDirection value, fmt::format_context& context) const;
};

/// A membership test's operation: belongs or not-belongs.
template<>
struct fmt::formatter<runir::kr::policy::ConditionOperation> : ygg::without_format_spec
{
    fmt::format_context::iterator format(runir::kr::policy::ConditionOperation value, fmt::format_context& context) const;
};

/// A membership change's operation: enter or exit.
template<>
struct fmt::formatter<runir::kr::policy::EffectOperation> : ygg::without_format_spec
{
    fmt::format_context::iterator format(runir::kr::policy::EffectOperation value, fmt::format_context& context) const;
};

/// A proof graph's vertex: state=... module=... initial=... goal=... alive=... unsolvable=...
template<tyr::TaskKind Kind>
struct fmt::formatter<urd::data<runir::kr::policy::ProgramProofVertexLabel<Kind>>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::data<runir::kr::policy::ProgramProofVertexLabel<Kind>>& value,
                                         fmt::format_context& context) const;
};

#endif

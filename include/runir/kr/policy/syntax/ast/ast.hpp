// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_AST_AST_HPP_
#define RUNIR_KR_POLICY_SYNTAX_AST_AST_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/syntax/grammar/ast/ast.hpp"
#include "runir/kr/policy/declarations.hpp"

#include <boost/optional.hpp>
#include <boost/spirit/home/x3/support/ast/position_tagged.hpp>
#include <boost/spirit/home/x3/support/ast/variant.hpp>
#include <cstdint>
#include <string>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::policy::ast
{
using Identifier = runir::kr::description_logic::grammar::ast::Identifier;

template<typename... Alternatives>
struct PositionedVariant : boost::spirit::x3::position_tagged, boost::spirit::x3::variant<Alternatives...>
{
    using Base = boost::spirit::x3::variant<Alternatives...>;
    using Base::Base;
    using Base::operator=;
};

struct Positive : boost::spirit::x3::position_tagged
{
};

struct Negative : boost::spirit::x3::position_tagged
{
};

struct EqualZero : boost::spirit::x3::position_tagged
{
};

struct GreaterZero : boost::spirit::x3::position_tagged
{
};

struct Increases : boost::spirit::x3::position_tagged
{
};

struct Decreases : boost::spirit::x3::position_tagged
{
};

struct Unchanged : boost::spirit::x3::position_tagged
{
};

struct ConditionObservation : PositionedVariant<Positive, Negative, EqualZero, GreaterZero>
{
    using Base = PositionedVariant<Positive, Negative, EqualZero, GreaterZero>;
    using Base::Base;
    using Base::operator=;
};

struct Condition : boost::spirit::x3::position_tagged
{
    ConditionObservation observation;
    Identifier feature;
};

struct EffectObservation : PositionedVariant<Positive, Negative, Unchanged, Increases, Decreases>
{
    using Base = PositionedVariant<Positive, Negative, Unchanged, Increases, Decreases>;
    using Base::Base;
    using Base::operator=;
};

struct Effect : boost::spirit::x3::position_tagged
{
    EffectObservation observation;
    Identifier feature;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
struct Argument : boost::spirit::x3::position_tagged
{
    using storage = urd::interned;
    Identifier symbol;
};

using ArgumentVariant = PositionedVariant<Argument<runir::kr::description_logic::ConceptTag>,
                                          Argument<runir::kr::description_logic::RoleTag>,
                                          Argument<runir::kr::description_logic::BooleanTag>,
                                          Argument<runir::kr::description_logic::NumericalTag>>;

template<runir::kr::description_logic::ValueCategoryTag Category>
struct Register : boost::spirit::x3::position_tagged
{
    using storage = urd::interned;
    Identifier symbol;
};

using RegisterVariant = PositionedVariant<Register<runir::kr::description_logic::ConceptTag>, Register<runir::kr::description_logic::RoleTag>>;

struct SymbolExpression : boost::spirit::x3::position_tagged
{
    Identifier symbol;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
struct Feature : boost::spirit::x3::position_tagged
{
    using storage = urd::interned;
    Identifier symbol;
    runir::kr::description_logic::grammar::ast::Constructor<Category> expression;
};

struct QueryFeature : boost::spirit::x3::position_tagged
{
    Identifier symbol;
    runir::kr::description_logic::grammar::ast::Query expression;
};

/// A feature read from a head of the module's Datalog program: a relation one is the head's rows (of the head's arity), a
/// Boolean one is true iff the nullary head has its row, a numerical one is the least value of the unary head (infinity
/// without a row).
template<runir::kr::features::FeatureTag Category>
struct HeadFeature : boost::spirit::x3::position_tagged
{
    Identifier symbol;
    Identifier head;
};

/// The features of a module: a relation feature's expression is a concept, a role or a query.
using FeatureVariant = PositionedVariant<HeadFeature<runir::kr::features::RelationTag>,
                                         Feature<runir::kr::description_logic::ConceptTag>,
                                         Feature<runir::kr::description_logic::RoleTag>,
                                         QueryFeature,
                                         HeadFeature<runir::kr::description_logic::BooleanTag>,
                                         Feature<runir::kr::description_logic::BooleanTag>,
                                         HeadFeature<runir::kr::description_logic::NumericalTag>,
                                         Feature<runir::kr::description_logic::NumericalTag>>;

struct NamedValue : boost::spirit::x3::position_tagged
{
    Identifier value;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
struct LoadRule : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Condition>> conditions;
    Identifier feature;
    Identifier slot;
    urd::Store<urd::sequence<Effect>> effects;
};

struct OrderTerm : boost::spirit::x3::position_tagged
{
    using storage = urd::interned;
    OrderDirection direction = OrderDirection::MIN;
    Identifier feature;
};

template<runir::kr::description_logic::ValueCategoryTag Category>
struct ChooseRule : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Condition>> conditions;
    Identifier feature;
    Identifier slot;
    urd::Store<urd::sequence<Effect>> effects;
    urd::Store<urd::sequence<OrderTerm>> order;
};

struct PolicyRule : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Condition>> conditions;
    urd::Store<urd::sequence<Effect>> effects;
};

struct ControlRule : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Condition>> conditions;
};

struct DoRule : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Condition>> conditions;
    Identifier action;
    urd::Store<urd::sequence<SymbolExpression>> arguments;
    urd::Store<urd::sequence<Effect>> effects;
};

struct ActionRule : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Condition>> conditions;
    Identifier action;
    Identifier feature;
    urd::Store<urd::sequence<Effect>> effects;
};

struct CallRule : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Condition>> conditions;
    Identifier callee;
    urd::Store<urd::sequence<SymbolExpression>> arguments;
    urd::Store<urd::sequence<Effect>> effects;
};

struct BacktrackRule : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Condition>> conditions;
};

/// (:argument name): one of a concept rule's action arguments.
struct ArgumentObject : boost::spirit::x3::position_tagged
{
    Identifier name;
};

/// (:register (:concept name)): a concept register's object.
struct RegisterObject : boost::spirit::x3::position_tagged
{
    Identifier name;
};

using Object = PositionedVariant<ArgumentObject, RegisterObject>;

struct XCondition : boost::spirit::x3::position_tagged
{
    bool belongs = false;
    Object object;
    Identifier feature;
};

struct XEffect : boost::spirit::x3::position_tagged
{
    bool enter = false;
    Object object;
    Identifier feature;
};

struct Crule : boost::spirit::x3::position_tagged
{
    Identifier action;
    urd::Store<urd::sequence<Identifier>> arguments;
    urd::Store<urd::sequence<Condition>> conditions;
    urd::Store<urd::sequence<XCondition>> xconditions;
    urd::Store<urd::sequence<XEffect>> xeffects;
    urd::Store<urd::sequence<Effect>> effects;
};

/// (:prec before after): a change of after's concept clears before's history.
struct ResetPair : boost::spirit::x3::position_tagged
{
    Identifier before;
    Identifier after;
};

using Rule = PositionedVariant<LoadRule<runir::kr::description_logic::ConceptTag>,
                               LoadRule<runir::kr::description_logic::RoleTag>,
                               PolicyRule,
                               ControlRule,
                               DoRule,
                               CallRule,
                               ChooseRule<runir::kr::description_logic::ConceptTag>,
                               ChooseRule<runir::kr::description_logic::RoleTag>,
                               ActionRule,
                               BacktrackRule,
                               Crule>;

struct RuleEntry : boost::spirit::x3::position_tagged
{
    Identifier symbol;
    Identifier source;
    boost::optional<Identifier> target;
    urd::Store<urd::sequence<Rule>> rules;
};

/// (relation term...): a rule head or a body atom. Terms are ?variables or object names.
struct DatalogAtom : boost::spirit::x3::position_tagged
{
    Identifier relation;
    urd::Store<urd::sequence<Identifier>> terms;
};

/// (goal p t...) or, for the goal's negative literals, (goal (not (p t...))).
struct DatalogGoalAtom : boost::spirit::x3::position_tagged
{
    Identifier predicate;
    urd::Store<urd::sequence<Identifier>> terms;
    bool negative = false;
};

/// (not atom)
struct DatalogNegation : boost::spirit::x3::position_tagged
{
    DatalogAtom atom;
};

/// (not (goal ...)): the goal does not contain that literal.
struct DatalogNegatedGoal : boost::spirit::x3::position_tagged
{
    DatalogGoalAtom atom;
};

enum class DatalogComparisonOperator : std::uint8_t
{
    EQUAL,
    NOT_EQUAL,
    LESS,
    LESS_EQUAL,
    GREATER,
    GREATER_EQUAL,
};

/// (op lhs rhs) with op one of = != < <= > >=
struct DatalogComparison : boost::spirit::x3::position_tagged
{
    DatalogComparisonOperator op = DatalogComparisonOperator::EQUAL;
    Identifier lhs;
    Identifier rhs;
};

enum class DatalogArithmeticOperator : std::uint8_t
{
    ADD,
    SUBTRACT,
    MULTIPLY,
    DIVIDE,
    MIN,
    MAX,
};

/// (= ?result (op lhs rhs)) with op one of + - * / min max
struct DatalogArithmetic : boost::spirit::x3::position_tagged
{
    Identifier result;
    DatalogArithmeticOperator op = DatalogArithmeticOperator::ADD;
    Identifier lhs;
    Identifier rhs;
};

/// A literal that an aggregate body may hold: anything but an aggregate.
using DatalogCondition = PositionedVariant<DatalogNegatedGoal, DatalogNegation, DatalogGoalAtom, DatalogArithmetic, DatalogComparison, DatalogAtom>;

enum class DatalogAggregateFunction : std::uint8_t
{
    COUNT,
    SUM,
    MIN,
    MAX,
};

/// (count ?result (condition...)) or (sum|min|max ?result ?value (condition...))
struct DatalogAggregate : boost::spirit::x3::position_tagged
{
    DatalogAggregateFunction function = DatalogAggregateFunction::COUNT;
    Identifier result;
    boost::optional<Identifier> value;
    urd::Store<urd::sequence<DatalogCondition>> body;
};

using DatalogLiteral = PositionedVariant<DatalogAggregate, DatalogCondition>;

/// (:rule head literal...)
/// (relation term... (min term)?): with a min as last term, the relation keeps per row of the other terms the least
/// value its rules derive (aggregates in recursion, Zaniolo et al. 2017).
struct DatalogHead : boost::spirit::x3::position_tagged
{
    Identifier relation;
    urd::Store<urd::sequence<Identifier>> terms;
    boost::optional<Identifier> min;
};

struct DatalogRule : boost::spirit::x3::position_tagged
{
    DatalogHead head;
    urd::Store<urd::sequence<DatalogLiteral>> body;
};

struct Module : boost::spirit::x3::position_tagged
{
    using storage = urd::interned;
    Identifier name;
    urd::Store<urd::sequence<ArgumentVariant>> arguments;
    urd::Store<urd::sequence<RegisterVariant>> registers;
    Identifier entry;
    urd::Store<urd::sequence<NamedValue>> memory_states;
    boost::optional<urd::Store<urd::sequence<DatalogRule>>> datalog;
    urd::Store<urd::sequence<FeatureVariant>> features;
    urd::Store<urd::sequence<RuleEntry>> rule_entries;
    /// Its :reset-spo section: present makes the module indexical.
    boost::optional<urd::Store<urd::sequence<ResetPair>>> reset_pairs;
};

struct Program : boost::spirit::x3::position_tagged
{
    using storage = urd::interned;
    Identifier entry;
    urd::Store<urd::sequence<Module>> modules;
};

}  // namespace runir::kr::policy::ast

#endif

// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_EXT_DL_AST_AST_HPP_
#define RUNIR_KR_PS_EXT_DL_AST_AST_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/dl/grammar/ast/ast.hpp"
#include "runir/kr/parser/ast.hpp"
#include "runir/kr/ps/base/dl/ast/ast.hpp"
#include "runir/kr/ps/ext/declarations.hpp"

#include <boost/optional.hpp>
#include <boost/spirit/home/x3/support/ast/position_tagged.hpp>
#include <boost/spirit/home/x3/support/ast/variant.hpp>
#include <cstdint>
#include <string>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::ps::ext::dl::ast
{
using Identifier = runir::kr::parser::ast::Identifier;

template<typename... Alternatives>
struct PositionedVariant : boost::spirit::x3::position_tagged, boost::spirit::x3::variant<Alternatives...>
{
    using Base = boost::spirit::x3::variant<Alternatives...>;
    using Base::Base;
    using Base::operator=;
};

using Condition = runir::kr::ps::base::dl::ast::Condition;
using Effect = runir::kr::ps::base::dl::ast::Effect;

template<runir::kr::dl::CategoryTag Category>
struct Argument : boost::spirit::x3::position_tagged
{
    using storage = urd::interned;
    Identifier symbol;
};

using ArgumentVariant = PositionedVariant<Argument<runir::kr::dl::ConceptTag>,
                                          Argument<runir::kr::dl::RoleTag>,
                                          Argument<runir::kr::dl::BooleanTag>,
                                          Argument<runir::kr::dl::NumericalTag>>;

template<runir::kr::dl::CategoryTag Category>
struct Register : boost::spirit::x3::position_tagged
{
    using storage = urd::interned;
    Identifier symbol;
};

using RegisterVariant = PositionedVariant<Register<runir::kr::dl::ConceptTag>, Register<runir::kr::dl::RoleTag>>;

struct SymbolExpression : boost::spirit::x3::position_tagged
{
    Identifier symbol;
};

template<runir::kr::dl::CategoryTag Category>
struct Feature : boost::spirit::x3::position_tagged
{
    using storage = urd::interned;
    Identifier symbol;
    runir::kr::dl::grammar::ast::Constructor<Category> expression;
};

struct QueryFeature : boost::spirit::x3::position_tagged
{
    Identifier symbol;
    runir::kr::dl::grammar::ast::Query expression;
};

/// A feature read from a head of the module's Datalog program: a concept one is the unary head's rows, a role one the
/// binary head's rows, a Boolean one is true iff the nullary head has its row, a numerical one is the least value of
/// the unary head (infinity without a row).
template<runir::kr::dl::CategoryTag Category>
struct HeadFeature : boost::spirit::x3::position_tagged
{
    Identifier symbol;
    Identifier head;
};

using FeatureVariant = PositionedVariant<HeadFeature<runir::kr::dl::ConceptTag>,
                                         Feature<runir::kr::dl::ConceptTag>,
                                         HeadFeature<runir::kr::dl::RoleTag>,
                                         Feature<runir::kr::dl::RoleTag>,
                                         HeadFeature<runir::kr::dl::BooleanTag>,
                                         Feature<runir::kr::dl::BooleanTag>,
                                         HeadFeature<runir::kr::dl::NumericalTag>,
                                         Feature<runir::kr::dl::NumericalTag>,
                                         QueryFeature>;

struct NamedValue : boost::spirit::x3::position_tagged
{
    Identifier value;
};

template<runir::kr::dl::CategoryTag Category>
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

template<runir::kr::dl::CategoryTag Category>
struct ChooseRule : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Condition>> conditions;
    Identifier feature;
    Identifier slot;
    urd::Store<urd::sequence<Effect>> effects;
    urd::Store<urd::sequence<OrderTerm>> order;
};

struct SketchRule : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Condition>> conditions;
    urd::Store<urd::sequence<Effect>> effects;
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
    Identifier query_feature;
    urd::Store<urd::sequence<Effect>> effects;
};

struct CallRule : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Condition>> conditions;
    Identifier callee;
    urd::Store<urd::sequence<SymbolExpression>> arguments;
};

struct BacktrackRule : boost::spirit::x3::position_tagged
{
    urd::Store<urd::sequence<Condition>> conditions;
};

using Rule = PositionedVariant<LoadRule<runir::kr::dl::ConceptTag>,
                               LoadRule<runir::kr::dl::RoleTag>,
                               SketchRule,
                               DoRule,
                               CallRule,
                               ChooseRule<runir::kr::dl::ConceptTag>,
                               ChooseRule<runir::kr::dl::RoleTag>,
                               ActionRule,
                               BacktrackRule>;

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
};

struct Program : boost::spirit::x3::position_tagged
{
    using storage = urd::interned;
    Identifier entry;
    urd::Store<urd::sequence<Module>> modules;
};

}  // namespace runir::kr::ps::ext::dl::ast

#endif

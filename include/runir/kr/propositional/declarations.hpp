// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_DECLARATIONS_HPP_
#define RUNIR_KR_PROPOSITIONAL_DECLARATIONS_HPP_


#include <boost/mp11.hpp>
#include <concepts>
#include <cstdint>
#include <stdexcept>
#include <memory>
#include <string_view>
#include <urd/elements/flat_containers_decl.hpp>
#include <urd/elements/index.hpp>

/// Propositional logic over Boolean features: nullary atoms of the state and the goal, constants, negation, the binary
/// connectives and the comparisons of truth values. Its inputs are features of other languages (propositional/outputs).
namespace runir::kr::propositional
{

/// The binary connectives.
enum class LogicalOperatorKind : std::uint8_t
{
    And,
    Or,
};

/// The comparisons of truth values.
enum class ComparisonOperatorKind : std::uint8_t
{
    Eq,
    Ne,
};

/// An operation of a binary operator record.
template<typename O>
concept OperatorKind = std::same_as<O, LogicalOperatorKind> || std::same_as<O, ComparisonOperatorKind>;

constexpr std::string_view keyword(LogicalOperatorKind operation)
{
    switch (operation)
    {
        case LogicalOperatorKind::And:
            return "b_and";
        case LogicalOperatorKind::Or:
            return "b_or";
    }
    throw std::logic_error("propositional::keyword: an unknown connective.");
}

/// Its enumerator's name: how ygg formats and serializes it (found by argument-dependent lookup), as in tyr.
constexpr std::string_view to_string(LogicalOperatorKind operation)
{
    switch (operation)
    {
        case LogicalOperatorKind::And:
            return "And";
        case LogicalOperatorKind::Or:
            return "Or";
    }
    throw std::logic_error("to_string: an unknown LogicalOperatorKind.");
}

/// The keyword of a comparison of truth values.
constexpr std::string_view keyword(ComparisonOperatorKind operation)
{
    switch (operation)
    {
        case ComparisonOperatorKind::Eq:
            return "b_eq";
        case ComparisonOperatorKind::Ne:
            return "b_neq";
    }
    throw std::logic_error("propositional::keyword: an unknown comparison.");
}

/// Its enumerator's name: how ygg formats and serializes it (found by argument-dependent lookup), as in tyr.
constexpr std::string_view to_string(ComparisonOperatorKind operation)
{
    switch (operation)
    {
        case ComparisonOperatorKind::Eq:
            return "Eq";
        case ComparisonOperatorKind::Ne:
            return "Ne";
    }
    throw std::logic_error("to_string: an unknown ComparisonOperatorKind.");
}

/**
 * Surface syntax: the keywords its parser reads (propositional/syntax/parser), each naming the
 * operation it parses to.
 */

struct BooleanEqTag
{
    static constexpr auto name = "BooleanEq";
    static constexpr auto keyword = "b_eq";
    static constexpr auto operation = ComparisonOperatorKind::Eq;
};

struct BooleanNeTag
{
    static constexpr auto name = "BooleanNe";
    static constexpr auto keyword = "b_neq";
    static constexpr auto operation = ComparisonOperatorKind::Ne;
};

struct BooleanConstantTag
{
    static constexpr auto name = "BooleanConstant";
    static constexpr auto keyword = "b_const";
};

struct AndTag
{
    static constexpr auto name = "And";
    static constexpr auto keyword = "b_and";
    static constexpr auto operation = LogicalOperatorKind::And;
};

struct OrTag
{
    static constexpr auto name = "Or";
    static constexpr auto keyword = "b_or";
    static constexpr auto operation = LogicalOperatorKind::Or;
};

struct NotTag
{
    static constexpr auto name = "Not";
    static constexpr auto keyword = "b_not";
};

/**
 * Records: a proposition over Boolean inputs (propositional/syntax). An
 * operand is a proposition (Expression).
 */

struct Constant
{
    static constexpr std::string_view name = "PropositionalConstant";
    using storage = urd::interned;
};

namespace inputs
{
/// A Boolean input: the value of the feature bound to it (a Feature<C> of the features repository, by index).
struct Input
{
    static constexpr std::string_view name = "PropositionalInput";
    using storage = urd::interned;
};
}

struct Not
{
    static constexpr std::string_view name = "PropositionalNot";
    using storage = urd::interned;
};

/// A connective (LogicalOperatorKind) or a comparison of truth values (ComparisonOperatorKind, Eq and Ne only).
template<OperatorKind O>
struct BinaryOperator
{
    static constexpr std::string_view name =
        std::same_as<O, LogicalOperatorKind> ? std::string_view("PropositionalConnective") : std::string_view("PropositionalComparison");
    using storage = urd::interned;
};

/// The records a proposition is one of.
using ExpressionTypes = boost::mp11::mp_list<Constant, inputs::Input, Not, BinaryOperator<LogicalOperatorKind>, BinaryOperator<ComparisonOperatorKind>>;

/// A proposition: an operand, and a propositional feature's expression.
using Expression = urd::index_variant<ExpressionTypes>;

/// The kinds of its repository.
using RepositoryTypes = ExpressionTypes;

/// The repository of RepositoryTypes (propositional/syntax/repository.hpp), a class of its own.
class Repository;

using RepositoryPtr = std::shared_ptr<Repository>;

}  // namespace runir::kr::propositional

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/propositional/syntax/repository.cpp: a source writing or comparing a record calls them instead of compiling them
/// for every record below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::propositional::Repository>
{
    using kinds = runir::kr::propositional::RepositoryTypes;
};

#endif

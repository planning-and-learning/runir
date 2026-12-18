// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_DECLARATIONS_HPP_
#define RUNIR_KR_ARITHMETIC_DECLARATIONS_HPP_

#include "runir/kr/description_logic/categories.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <cstdint>
#include <stdexcept>
#include <memory>
#include <string_view>
#include <urd/elements/flat_containers_decl.hpp>
#include <urd/elements/index.hpp>
#include <urd/elements/out_of_line.hpp>

/// Arithmetic over numerical features: constants, operations and comparisons (an arithmetic atom is a proposition, a
/// Boolean feature). Its inputs are features of other languages (arithmetic/outputs).
namespace runir::kr::arithmetic
{

/// The binary operations on numbers.
enum class ArithmeticOperatorKind : std::uint8_t
{
    Add,
    Sub,
    Mul,
    Div,
    Min,
    Max,
};

/// The comparisons of numbers.
enum class ComparisonOperatorKind : std::uint8_t
{
    Eq,
    Ne,
    Lt,
    Le,
    Gt,
    Ge,
};

/// Its enumerator's name: how ygg formats and serializes it (found by argument-dependent lookup), as in tyr.
constexpr std::string_view to_string(ComparisonOperatorKind operation)
{
    switch (operation)
    {
        case ComparisonOperatorKind::Eq:
            return "Eq";
        case ComparisonOperatorKind::Ne:
            return "Ne";
        case ComparisonOperatorKind::Lt:
            return "Lt";
        case ComparisonOperatorKind::Le:
            return "Le";
        case ComparisonOperatorKind::Gt:
            return "Gt";
        case ComparisonOperatorKind::Ge:
            return "Ge";
    }
    throw std::logic_error("to_string: an unknown ComparisonOperatorKind.");
}

/// An operation of a binary operator record: an arithmetic operation, or a comparison of numbers.
template<typename O>
concept OperatorKind = std::same_as<O, ArithmeticOperatorKind> || std::same_as<O, ComparisonOperatorKind>;

constexpr std::string_view keyword(ArithmeticOperatorKind operation)
{
    switch (operation)
    {
        case ArithmeticOperatorKind::Add:
            return "n_add";
        case ArithmeticOperatorKind::Sub:
            return "n_sub";
        case ArithmeticOperatorKind::Mul:
            return "n_mul";
        case ArithmeticOperatorKind::Div:
            return "n_div";
        case ArithmeticOperatorKind::Min:
            return "n_min";
        case ArithmeticOperatorKind::Max:
            return "n_max";
    }
    throw std::logic_error("arithmetic::keyword: an unknown operation.");
}

/// Its enumerator's name: how ygg formats and serializes it (found by argument-dependent lookup), as in tyr.
constexpr std::string_view to_string(ArithmeticOperatorKind operation)
{
    switch (operation)
    {
        case ArithmeticOperatorKind::Add:
            return "Add";
        case ArithmeticOperatorKind::Sub:
            return "Sub";
        case ArithmeticOperatorKind::Mul:
            return "Mul";
        case ArithmeticOperatorKind::Div:
            return "Div";
        case ArithmeticOperatorKind::Min:
            return "Min";
        case ArithmeticOperatorKind::Max:
            return "Max";
    }
    throw std::logic_error("to_string: an unknown ArithmeticOperatorKind.");
}

/// The keyword of a comparison of numbers.
constexpr std::string_view keyword(ComparisonOperatorKind operation)
{
    switch (operation)
    {
        case ComparisonOperatorKind::Eq:
            return "b_eq";
        case ComparisonOperatorKind::Ne:
            return "b_neq";
        case ComparisonOperatorKind::Lt:
            return "b_lt";
        case ComparisonOperatorKind::Le:
            return "b_le";
        case ComparisonOperatorKind::Gt:
            return "b_gt";
        case ComparisonOperatorKind::Ge:
            return "b_ge";
    }
    throw std::logic_error("arithmetic::keyword: an unknown comparison.");
}

/**
 * Surface syntax: the keywords the expression parser reads (description_logic/syntax/parser), each naming the
 * operation it parses to.
 */

struct NumericalEqTag
{
    static constexpr auto name = "NumericalEq";
    static constexpr auto keyword = "b_eq";
    static constexpr auto operation = ComparisonOperatorKind::Eq;
};

struct NumericalNeTag
{
    static constexpr auto name = "NumericalNe";
    static constexpr auto keyword = "b_neq";
    static constexpr auto operation = ComparisonOperatorKind::Ne;
};

struct NumericalLtTag
{
    static constexpr auto name = "NumericalLt";
    static constexpr auto keyword = "b_lt";
    static constexpr auto operation = ComparisonOperatorKind::Lt;
};

struct NumericalLeTag
{
    static constexpr auto name = "NumericalLe";
    static constexpr auto keyword = "b_le";
    static constexpr auto operation = ComparisonOperatorKind::Le;
};

struct NumericalGtTag
{
    static constexpr auto name = "NumericalGt";
    static constexpr auto keyword = "b_gt";
    static constexpr auto operation = ComparisonOperatorKind::Gt;
};

struct NumericalGeTag
{
    static constexpr auto name = "NumericalGe";
    static constexpr auto keyword = "b_ge";
    static constexpr auto operation = ComparisonOperatorKind::Ge;
};

struct NumericalConstantTag
{
    static constexpr auto name = "NumericalConstant";
    static constexpr auto keyword = "n_const";
};

struct AddTag
{
    static constexpr auto name = "Add";
    static constexpr auto keyword = "n_add";
    static constexpr auto operation = ArithmeticOperatorKind::Add;
};

struct SubTag
{
    static constexpr auto name = "Sub";
    static constexpr auto keyword = "n_sub";
    static constexpr auto operation = ArithmeticOperatorKind::Sub;
};

struct MulTag
{
    static constexpr auto name = "Mul";
    static constexpr auto keyword = "n_mul";
    static constexpr auto operation = ArithmeticOperatorKind::Mul;
};

struct DivTag
{
    static constexpr auto name = "Div";
    static constexpr auto keyword = "n_div";
    static constexpr auto operation = ArithmeticOperatorKind::Div;
};

struct MinTag
{
    static constexpr auto name = "Min";
    static constexpr auto keyword = "n_min";
    static constexpr auto operation = ArithmeticOperatorKind::Min;
};

struct MaxTag
{
    static constexpr auto name = "Max";
    static constexpr auto keyword = "n_max";
    static constexpr auto operation = ArithmeticOperatorKind::Max;
};

/**
 * Records: a term over numerical inputs, or an arithmetic atom comparing two (arithmetic/syntax). An operand is a term
 * (Term).
 */

/// A number.
struct Constant
{
    static constexpr std::string_view name = "ArithmeticConstant";
    using storage = urd::interned;
};

namespace inputs
{
/// A numerical input: the value of the feature bound to it (a Feature<C> of the features repository, by index).
struct Input
{
    static constexpr std::string_view name = "ArithmeticInput";
    using storage = urd::interned;
};
}

/// An operation (ArithmeticOperatorKind: a term) or a comparison (ComparisonOperatorKind: an arithmetic atom) of two
/// terms.
template<OperatorKind O>
struct BinaryOperator
{
    static constexpr std::string_view name =
        std::same_as<O, ArithmeticOperatorKind> ? std::string_view("ArithmeticOperation") : std::string_view("ArithmeticComparison");
    using storage = urd::interned;
};

/// The records a term (a number) is one of, and an arithmetic atom (a truth value).
using NumericalExpressionTypes = boost::mp11::mp_list<Constant, inputs::Input, BinaryOperator<ArithmeticOperatorKind>>;
using BooleanExpressionTypes = boost::mp11::mp_list<BinaryOperator<ComparisonOperatorKind>>;

/// A term: an operand.
using Term = urd::index_variant<NumericalExpressionTypes>;

/// The kinds of its repository.
using RepositoryTypes = boost::mp11::mp_append<NumericalExpressionTypes, BooleanExpressionTypes>;

/// The repository of RepositoryTypes (arithmetic/syntax/repository.hpp), a class of its own.
class Repository;

using RepositoryPtr = std::shared_ptr<Repository>;

}  // namespace runir::kr::arithmetic

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/arithmetic/syntax/repository.cpp: a source writing or comparing a record calls them instead of compiling them
/// for every record below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::arithmetic::Repository>
{
    using kinds = runir::kr::arithmetic::RepositoryTypes;
};

#endif

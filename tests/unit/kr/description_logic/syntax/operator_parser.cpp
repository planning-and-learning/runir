// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include <gtest/gtest.h>
#include <runir/kr/features/syntax/parser/parser.hpp>

namespace runir::tests
{

TEST(RunirTests, DescriptionLogicParserAcceptsComparisonsAndConstants)
{
    // Valid expressions for the new constructors parse without error.
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::NumericalTag>("(n_const 3)"));
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::BooleanTag>("(b_const true)"));
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::BooleanTag>("(b_const false)"));
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::BooleanTag>("(b_lt (n_count (c_top)) (n_const 3))"));
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::BooleanTag>("(b_eq (n_count (c_top)) (n_const 0))"));
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::BooleanTag>("(b_ge (n_const 5) (n_const 2))"));
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::BooleanTag>("(b_eq (b_const true) (b_const false))"));
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::BooleanTag>("(b_neq (b_nonempty (c_top)) (b_const true))"));

    // The other constructors still parse.
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::NumericalTag>("(n_count (c_top))"));
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::BooleanTag>("(b_nonempty (c_top))"));

    // Malformed expressions are rejected.
    EXPECT_ANY_THROW(kr::features::parser::parse_ast<kr::features::NumericalTag>("(n_const)"));
    EXPECT_ANY_THROW(kr::features::parser::parse_ast<kr::features::BooleanTag>("(b_lt (n_const 1))"));
    EXPECT_ANY_THROW(kr::features::parser::parse_ast<kr::features::BooleanTag>("(b_bogus true)"));

    // New arithmetic / logical / min-max operators parse.
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::NumericalTag>("(n_add (n_const 1) (n_const 2))"));
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::NumericalTag>("(n_sub (n_const 1) (n_const 2))"));
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::NumericalTag>("(n_mul (n_count (c_top)) (n_const 2))"));
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::NumericalTag>("(n_div (n_const 6) (n_const 0))"));
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::NumericalTag>("(n_min (n_const 1) (n_max (n_const 2) (n_const 3)))"));
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::BooleanTag>("(b_and (b_const true) (b_or (b_const false) (b_not (b_const true))))"));
    EXPECT_ANY_THROW(kr::features::parser::parse_ast<kr::features::NumericalTag>("(n_add (n_const 1))"));
    EXPECT_ANY_THROW(kr::features::parser::parse_ast<kr::features::BooleanTag>("(b_not (b_const true) (b_const false))"));
}

TEST(RunirTests, RelationalSyntaxParses)
{
    const auto expression = R"((n_count (q_select_value X "constant" (q_project (X) (q_input (X Y Z) (q_atomic_goal "triple" true))))))";
    EXPECT_NO_THROW(kr::features::parser::parse_ast<kr::features::NumericalTag>(expression));
    EXPECT_ANY_THROW(kr::features::parser::parse_ast<kr::features::NumericalTag>("(n_count q_0)"));
    EXPECT_ANY_THROW(kr::features::parser::parse_ast<kr::features::NumericalTag>("(n_count (q_join (q_input (X) (c_top))))"));
}

}  // namespace runir::tests

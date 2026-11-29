// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/database/syntax/formatter.hpp"

#include "query_helpers.hpp"
#include "yggdrasil/formatting/formatter.hpp"

#include <array>
#include <cstdint>
#include <gtest/gtest.h>
#include <initializer_list>
#include <iterator>
#include <string>

namespace runir::tests
{

TEST(YggdrasilTests, DatabaseQueryPlanFormatterPreservesExplanation)
{
    using Column = urd::index<ygg::Column>;
    auto repository = qb::repository();
    const std::array<urd::data<ygg::ColumnLayout>, 2> columns { urd::data<ygg::ColumnLayout> { Column(3), ygg::type_id<double> },
                                                                urd::data<ygg::ColumnLayout> { Column(8), ygg::type_id<std::int32_t> } };
    const auto input = qb::input(repository, 7, columns);
    const auto nullary = qb::input(repository, 2, std::initializer_list<Column> {});
    const auto join = qb::generic_join(repository, { input, nullary }, { Column(3), Column(8) }, { Column(8), Column(3) });
    const auto plan = runir::kr::database::compile_plan({ join, input });
    const std::string expected = "0: input() columns=[3:5,8:2] slot=7\n"
                                 "1: input() columns=[] slot=2\n"
                                 "2: generic_join(0,1) columns=[8:2,3:5] variables=[3,8]\n"
                                 "roots=[2,0]\n";
    EXPECT_EQ(fmt::format("{}", plan), expected);
    EXPECT_EQ(ygg::to_string(plan), expected);
    EXPECT_EQ(kr::database::explain(plan), expected);
    std::string appended;
    fmt::format_to(std::back_inserter(appended), "before{}after", plan);
    EXPECT_EQ(appended, "before" + expected + "after");
}

TEST(YggdrasilTests, DatabaseQueryPlanFormatterHandlesEmptyPlans)
{
    const kr::database::QueryPlan plan;
    EXPECT_EQ(fmt::format("{}", plan), "roots=[]\n");
    EXPECT_EQ(kr::database::explain(plan), "roots=[]\n");
}

}  // namespace runir::tests

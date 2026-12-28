// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/relational/syntax/query.hpp"

#include <urd/elements/copy.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::kr::relational
{
urd::Sequence<size_t> input_slots(std::span<const QueryView<>> roots)
{
    auto slots = urd::Sequence<size_t>();
    for (const auto query : reachable(roots))
        if (is<QueryInputTag>(query))
            slots.push_back(as<QueryInputTag>(query).input_slot());
    std::ranges::sort(slots);
    const auto [first, last] = std::ranges::unique(slots);
    slots.erase(first, last);
    return slots;
}
}

namespace runir::kr::relational
{
QueryPlan compile_plan(std::span<const QueryView<>> roots)
{
    if (roots.empty())
        return QueryPlan {};
    auto repository = std::make_shared<Repository>();
    Builder builder;
    urd::Sequence<urd::index<Query<>>> outputs;
    for (const auto root : roots)
        outputs.push_back(urd::copy(root, *repository, builder).index());
    return QueryPlan(std::move(repository), std::move(outputs));
}
}

namespace runir::kr::relational
{
QueryPlan compile_plan(std::initializer_list<QueryView<>> roots) { return compile_plan(std::span<const QueryView<>>(roots)); }
}

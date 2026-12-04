// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/database/syntax/operator_builder.hpp"

namespace runir::kr::database
{
QueryView<> OperatorBuilder::generic_join(std::span<const QueryView<>> atoms, std::span<const urd::index<ygg::Column>> order)
{
    return make<QueryGenericJoinTag>(
        [&](auto& data)
        {
            for (const auto atom : atoms)
                urd::append(data.inputs, atom);
            data.variable_order.assign(order.begin(), order.end());
            data.output_order.assign(order.begin(), order.end());
        });
}
}

// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/relational/expression/syntax/syntactic_complexity.hpp"

#include "runir/kr/relational/expression/syntax/repository.hpp"

#include <cstddef>
#include <variant>

namespace runir::kr::relational::expression
{

std::size_t syntactic_complexity(const QueryView<>& view)
{
    return std::visit([](auto child) { return syntactic_complexity(child); }, view.variant());
}

}  // namespace runir::kr::relational::expression

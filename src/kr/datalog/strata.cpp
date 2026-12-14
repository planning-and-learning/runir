// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/datalog/detail/strata.hpp"

#include "runir/kr/datalog/detail/program.hpp"

#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::kr::datalog::detail
{
urd::Store<urd::sequence<Version>>& Stratum::reads(const CompiledRule& rule, Version all)
{
    m_reads.assign(rule.literals.size(), all);
    return m_reads;
}
}  // namespace runir::kr::datalog::detail

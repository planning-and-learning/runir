// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_PROOF_STATUS_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_PROOF_STATUS_HPP_

#include <yggdrasil/formatting/without_format_spec.hpp>

#include <cstdint>
#include <fmt/format.h>
#include <stdexcept>
#include <string_view>

namespace runir::kr::policy
{

/// How a program search ended.
enum class ProofStatus : std::uint8_t
{
    SUCCESS,
    FAILURE,
    OUT_OF_TIME,
    OUT_OF_STATES,
};

constexpr std::string_view to_string(ProofStatus status)
{
    switch (status)
    {
        case ProofStatus::SUCCESS:
            return "success";
        case ProofStatus::FAILURE:
            return "failure";
        case ProofStatus::OUT_OF_TIME:
            return "out_of_time";
        case ProofStatus::OUT_OF_STATES:
            return "out_of_states";
    }
    throw std::invalid_argument("invalid ProofStatus");
}

}  // namespace runir::kr::policy

/// A proof status: its name (to_string); defined in src/kr/policy/syntax/formatter_feature.cpp.
template<>
struct fmt::formatter<runir::kr::policy::ProofStatus> : ygg::without_format_spec
{
    fmt::format_context::iterator format(runir::kr::policy::ProofStatus value, fmt::format_context& context) const;
};

#endif

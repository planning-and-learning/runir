// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_OBJECT_REFERENCE_HPP_
#define RUNIR_KR_POLICY_SYNTAX_OBJECT_REFERENCE_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/policy/declarations.hpp"

#include <compare>
#include <urd/elements/flat_containers.hpp>
#include <urd/elements/index.hpp>
#include <yggdrasil/core/unsigned_integer.hpp>

namespace runir::kr::policy
{

/// An argument's position: a nonnegative integer of its own type (no index: nothing resolves it).
struct ArgumentPosition : ygg::UnsignedInteger<ArgumentPosition>
{
    using UnsignedInteger::UnsignedInteger;
};

}

#endif

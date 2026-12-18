// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_RULE_VARIANT_DATA_HPP_
#define RUNIR_KR_POLICY_SYNTAX_RULE_VARIANT_DATA_HPP_

#include "runir/kr/policy/declarations.hpp"

#include <boost/mp11.hpp>
#include <cista/containers/string.h>
#include <cista/containers/variant.h>
#include <string>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <utility>
#include <variant>

namespace runir::kr::policy
{

/// The concrete rule a rule variant holds: one of the rule kinds.
using ConcreteRuleVariant = urd::index_variant<runir::kr::policy::ConcreteRuleTypes>;

}  // namespace runir::kr::policy

namespace urd
{

/// A rule variant: a named rule of one of the rule kinds.
template<>
struct data<runir::kr::policy::RuleVariant>
{
    urd::key<runir::kr::policy::RuleVariant> index;
    urd::flat_string symbol;
    runir::kr::policy::ConcreteRuleVariant variant;

    data() = default;

    data(urd::flat_string symbol_, runir::kr::policy::ConcreteRuleVariant variant_) : index(), symbol(std::move(symbol_)), variant(std::move(variant_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"symbol", &data::symbol>, urd::field<"variant", &data::variant>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::policy::RuleVariant> key() const noexcept { return urd::key<runir::kr::policy::RuleVariant>(index); }
};

}  // namespace urd

#endif

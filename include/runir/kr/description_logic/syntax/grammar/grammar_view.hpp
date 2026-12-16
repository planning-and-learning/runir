// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_GRAMMAR_VIEW_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_GRAMMAR_VIEW_HPP_

#include "runir/kr/description_logic/syntax/grammar/grammar_data.hpp"

#include <concepts>
#include <tuple>
#include <tyr/formalism/planning/domain_view.hpp>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>

namespace urd
{
template<typename V>
struct view_mixin<runir::kr::description_logic::grammar::GrammarTag, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto concept_start() const noexcept { return self().template member<&urd::record_of<V>::concept_start>(); }

    auto role_start() const noexcept { return self().template member<&urd::record_of<V>::role_start>(); }

    auto concept_derivation_rules() const noexcept { return self().template member<&urd::record_of<V>::concept_derivation_rules>(); }

    auto role_derivation_rules() const noexcept { return self().template member<&urd::record_of<V>::role_derivation_rules>(); }

    auto domain() const noexcept { return self().template member<&urd::record_of<V>::domain>(); }

    // user: one getter templated on the tag over the fields it chooses (next to the record), besides the plain getters.
    template<runir::kr::description_logic::CategoryTag Category>
    auto start() const noexcept
    {
        if constexpr (std::same_as<Category, runir::kr::description_logic::ConceptTag>)
            return self().template member<&urd::record_of<V>::concept_start>();
        else if constexpr (std::same_as<Category, runir::kr::description_logic::RoleTag>)
            return self().template member<&urd::record_of<V>::role_start>();
        else
        {
            static_assert(false, "unhandled DL category in start");
        }
    }

    // user: one getter templated on the tag over the fields it chooses (next to the record), besides the plain getters.
    template<runir::kr::description_logic::CategoryTag Category>
    auto derivation_rules() const noexcept
    {
        if constexpr (std::same_as<Category, runir::kr::description_logic::ConceptTag>)
            return self().template member<&urd::record_of<V>::concept_derivation_rules>();
        else if constexpr (std::same_as<Category, runir::kr::description_logic::RoleTag>)
            return self().template member<&urd::record_of<V>::role_derivation_rules>();
        else
        {
            static_assert(false, "unhandled DL category in derivation_rules");
        }
    }
};
}  // namespace urd

#endif

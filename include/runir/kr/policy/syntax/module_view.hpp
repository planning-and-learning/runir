// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_MODULE_VIEW_HPP_
#define RUNIR_KR_POLICY_SYNTAX_MODULE_VIEW_HPP_

#include "runir/kr/dl/syntax/argument_view.hpp"
#include "runir/kr/dl/syntax/register_view.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/syntax/module_data.hpp"
#include "runir/kr/policy/syntax/reset_pair_view.hpp"
#include "runir/kr/policy/syntax/memory_state_view.hpp"
#include "runir/kr/policy/syntax/module_symbol_view.hpp"
#include "runir/kr/policy/syntax/rule_variant_view.hpp"

#include <concepts>
#include <cstddef>
#include <string_view>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>

namespace runir::kr::policy
{
/// The syntactic complexity of a module (defined in syntactic_complexity.hpp), declared before its view, whose
/// functions() list it.
template<typename C>
std::size_t syntactic_complexity(const urd::index_view<Module, C>& view);
}  // namespace runir::kr::policy

namespace urd
{
template<typename V>
struct view_mixin<runir::kr::policy::Module, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    [[nodiscard]] auto symbol() const noexcept { return self().template member<&urd::record_of<V>::symbol>(); }

    [[nodiscard]] auto concept_arguments() const noexcept { return self().template member<&urd::record_of<V>::concept_arguments>(); }

    [[nodiscard]] auto role_arguments() const noexcept { return self().template member<&urd::record_of<V>::role_arguments>(); }

    [[nodiscard]] auto boolean_arguments() const noexcept { return self().template member<&urd::record_of<V>::boolean_arguments>(); }

    [[nodiscard]] auto numerical_arguments() const noexcept { return self().template member<&urd::record_of<V>::numerical_arguments>(); }

    [[nodiscard]] auto concept_registers() const noexcept { return self().template member<&urd::record_of<V>::concept_registers>(); }

    [[nodiscard]] auto role_registers() const noexcept { return self().template member<&urd::record_of<V>::role_registers>(); }

    [[nodiscard]] auto concept_features() const noexcept { return self().template member<&urd::record_of<V>::concept_features>(); }

    [[nodiscard]] auto role_features() const noexcept { return self().template member<&urd::record_of<V>::role_features>(); }

    [[nodiscard]] auto boolean_features() const noexcept { return self().template member<&urd::record_of<V>::boolean_features>(); }

    [[nodiscard]] auto numerical_features() const noexcept { return self().template member<&urd::record_of<V>::numerical_features>(); }

    [[nodiscard]] auto query_features() const noexcept { return self().template member<&urd::record_of<V>::query_features>(); }

    [[nodiscard]] auto entry_memory_state() const noexcept { return self().template member<&urd::record_of<V>::entry_memory_state>(); }

    [[nodiscard]] auto memory_states() const noexcept { return self().template member<&urd::record_of<V>::memory_states>(); }

    [[nodiscard]] auto memory_transitions() const noexcept { return self().template member<&urd::record_of<V>::memory_transitions>(); }

    /// The rules of its :datalog section as written; empty without one.
    [[nodiscard]] std::string_view datalog() const noexcept { return std::string_view(self().template member<&urd::record_of<V>::datalog>()); }

    /// Whether it has a :reset-spo section: then its concept features have histories.
    [[nodiscard]] bool indexical() const noexcept { return self().template member<&urd::record_of<V>::indexical>(); }

    /// Its :reset-spo section's pairs: a change of `after` clears `before`'s history.
    [[nodiscard]] auto reset_pairs() const noexcept { return self().template member<&urd::record_of<V>::reset_pairs>(); }

    // user: one getter templated on the tag over the fields it chooses (next to the record), besides the plain getters.
    template<runir::kr::dl::CategoryTag Category>
    [[nodiscard]] auto arguments() const noexcept
    {
        if constexpr (std::same_as<Category, runir::kr::dl::ConceptTag>)
            return concept_arguments();
        else if constexpr (std::same_as<Category, runir::kr::dl::RoleTag>)
            return role_arguments();
        else if constexpr (std::same_as<Category, runir::kr::dl::BooleanTag>)
            return boolean_arguments();
        else if constexpr (std::same_as<Category, runir::kr::dl::NumericalTag>)
            return numerical_arguments();
    }

    // user: one getter templated on the tag over the fields it chooses (next to the record), besides the plain getters.
    template<runir::kr::dl::CategoryTag Category>
    [[nodiscard]] auto registers() const noexcept
        requires(std::same_as<Category, runir::kr::dl::ConceptTag> || std::same_as<Category, runir::kr::dl::RoleTag>)
    {
        if constexpr (std::same_as<Category, runir::kr::dl::ConceptTag>)
            return concept_registers();
        else
            return role_registers();
    }

    // user: one getter templated on the tag over the fields it chooses (next to the record), besides the plain getters.
    template<typename FeatureTag>
    [[nodiscard]] auto features() const noexcept
    {
        if constexpr (std::same_as<FeatureTag, runir::kr::dl::ConceptTag>)
            return concept_features();
        else if constexpr (std::same_as<FeatureTag, runir::kr::dl::RoleTag>)
            return role_features();
        else if constexpr (std::same_as<FeatureTag, runir::kr::dl::BooleanTag>)
            return boolean_features();
        else if constexpr (std::same_as<FeatureTag, runir::kr::dl::NumericalTag>)
            return numerical_features();
        else if constexpr (std::same_as<FeatureTag, runir::kr::features::QueryFeature>)
            return query_features();
        else
        {
            static_assert(false, "unhandled feature tag in Module::features");
        }
    }

    static constexpr auto functions() noexcept
    {
        // syntactic_complexity() where it is defined: a stored view's (index_view).
        if constexpr (urd::Indexed<V>)
            return urd::Functions<urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::policy::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};
}  // namespace urd

#endif

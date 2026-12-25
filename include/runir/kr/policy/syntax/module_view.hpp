// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SYNTAX_MODULE_VIEW_HPP_
#define RUNIR_KR_POLICY_SYNTAX_MODULE_VIEW_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/indexicals/syntax/argument_view.hpp"
#include "runir/kr/indexicals/syntax/register_view.hpp"
#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/syntax/memory_state_view.hpp"
#include "runir/kr/policy/syntax/module_data.hpp"
#include "runir/kr/policy/syntax/module_symbol_view.hpp"
#include "runir/kr/policy/syntax/reset_pair_view.hpp"
#include "runir/kr/policy/syntax/rule_variant_view.hpp"

#include <concepts>
#include <cstddef>
#include <fmt/base.h>
#include <string_view>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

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
    [[nodiscard]] auto symbol() const noexcept { return member<&record_of<V>::symbol>(*this); }

    [[nodiscard]] auto relation_arguments() const noexcept { return member<&record_of<V>::relation_arguments>(*this); }

    [[nodiscard]] auto boolean_arguments() const noexcept { return member<&record_of<V>::boolean_arguments>(*this); }

    [[nodiscard]] auto numerical_arguments() const noexcept { return member<&record_of<V>::numerical_arguments>(*this); }

    [[nodiscard]] auto registers() const noexcept { return member<&record_of<V>::registers>(*this); }

    [[nodiscard]] auto relation_features() const noexcept { return member<&record_of<V>::relation_features>(*this); }

    [[nodiscard]] auto boolean_features() const noexcept { return member<&record_of<V>::boolean_features>(*this); }

    [[nodiscard]] auto numerical_features() const noexcept { return member<&record_of<V>::numerical_features>(*this); }

    [[nodiscard]] auto entry_memory_state() const noexcept { return member<&record_of<V>::entry_memory_state>(*this); }

    [[nodiscard]] auto memory_states() const noexcept { return member<&record_of<V>::memory_states>(*this); }

    [[nodiscard]] auto memory_transitions() const noexcept { return member<&record_of<V>::memory_transitions>(*this); }

    /// The rules of its :datalog section as written; empty without one.
    [[nodiscard]] std::string_view datalog() const noexcept { return std::string_view(member<&record_of<V>::datalog>(*this)); }

    /// Whether it has a :reset-spo section: then its relation features of arity 1 have histories.
    [[nodiscard]] bool indexical() const noexcept { return member<&record_of<V>::indexical>(*this); }

    /// Its :reset-spo section's pairs: a change of `after` clears `before`'s history.
    [[nodiscard]] auto reset_pairs() const noexcept { return member<&record_of<V>::reset_pairs>(*this); }

    // user: one getter templated on the tag over the fields it chooses (next to the record), besides the plain getters.
    template<runir::kr::features::FeatureTag Category>
    [[nodiscard]] auto arguments(Category /*kind*/) const noexcept
    {
        if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
            return relation_arguments();
        else if constexpr (std::same_as<Category, runir::kr::features::BooleanTag>)
            return boolean_arguments();
        else if constexpr (std::same_as<Category, runir::kr::features::NumericalTag>)
            return numerical_arguments();
    }

    // user: one getter templated on the tag over the fields it chooses (next to the record), besides the plain getters.
    template<typename FeatureTag>
    [[nodiscard]] auto features(FeatureTag /*kind*/) const noexcept
    {
        if constexpr (std::same_as<FeatureTag, runir::kr::features::RelationTag>)
            return relation_features();
        else if constexpr (std::same_as<FeatureTag, runir::kr::features::BooleanTag>)
            return boolean_features();
        else if constexpr (std::same_as<FeatureTag, runir::kr::features::NumericalTag>)
            return numerical_features();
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

/// A module: (:module its symbol, arguments, registers, entry, memory, features and rules), one per line.
template<>
struct fmt::formatter<runir::kr::policy::ModuleView> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::policy::ModuleView& value, fmt::format_context& context) const;
};

#endif

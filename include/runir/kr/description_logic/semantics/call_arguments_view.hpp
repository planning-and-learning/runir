// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_CALL_ARGUMENTS_VIEW_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SEMANTICS_CALL_ARGUMENTS_VIEW_HPP_

#include "runir/kr/description_logic/semantics/call_arguments_data.hpp"
#include "runir/kr/description_logic/semantics/denotation_view.hpp"

#include <concepts>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>

namespace urd
{
template<typename V>
struct view_mixin<runir::kr::description_logic::semantics::CallArguments, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto concept_arguments() const noexcept { return self().template member<&urd::record_of<V>::concept_arguments>(); }

    auto role_arguments() const noexcept { return self().template member<&urd::record_of<V>::role_arguments>(); }

    auto boolean_arguments() const noexcept { return self().template member<&urd::record_of<V>::boolean_arguments>(); }

    auto numerical_arguments() const noexcept { return self().template member<&urd::record_of<V>::numerical_arguments>(); }

    template<runir::kr::description_logic::ValueCategoryTag Category>
    auto arguments() const noexcept
    {
        if constexpr (std::same_as<Category, runir::kr::description_logic::ConceptTag>)
            return concept_arguments();
        else if constexpr (std::same_as<Category, runir::kr::description_logic::RoleTag>)
            return role_arguments();
        else if constexpr (std::same_as<Category, runir::kr::description_logic::BooleanTag>)
            return boolean_arguments();
        else if constexpr (std::same_as<Category, runir::kr::description_logic::NumericalTag>)
            return numerical_arguments();
        else
            static_assert(false, "unhandled argument category");
    }

    template<runir::kr::description_logic::ValueCategoryTag Category>
    auto at(runir::kr::description_logic::ArgumentIdentifier<Category> arg) const
    { return arguments<Category>().at(static_cast<size_t>(ygg::uint_t(arg.value))); }

    static constexpr auto functions() noexcept
    {
        return urd::Functions<urd::function<"at", &view_mixin::template at<runir::kr::description_logic::ConceptTag>, urd::arg<"arg">>,
                              urd::function<"at", &view_mixin::template at<runir::kr::description_logic::RoleTag>, urd::arg<"arg">>,
                              urd::function<"at", &view_mixin::template at<runir::kr::description_logic::BooleanTag>, urd::arg<"arg">>,
                              urd::function<"at", &view_mixin::template at<runir::kr::description_logic::NumericalTag>, urd::arg<"arg">>> {};
    }
};
}  // namespace urd

#endif

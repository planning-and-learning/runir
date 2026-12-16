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
    auto relation_arguments() const noexcept { return self().template member<&urd::record_of<V>::relation_arguments>(); }

    auto boolean_arguments() const noexcept { return self().template member<&urd::record_of<V>::boolean_arguments>(); }

    auto numerical_arguments() const noexcept { return self().template member<&urd::record_of<V>::numerical_arguments>(); }

    template<runir::kr::features::FeatureTag Category>
    auto arguments() const noexcept
    {
        if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
            return relation_arguments();
        else if constexpr (std::same_as<Category, runir::kr::features::BooleanTag>)
            return boolean_arguments();
        else if constexpr (std::same_as<Category, runir::kr::features::NumericalTag>)
            return numerical_arguments();
        else
            static_assert(false, "unhandled argument category");
    }

    template<runir::kr::features::FeatureTag Category>
    auto at(runir::kr::features::ArgumentIdentifier<Category> arg) const
    { return arguments<Category>().at(static_cast<size_t>(ygg::uint_t(arg.value))); }

    static constexpr auto functions() noexcept
    {
        return urd::Functions<urd::function<"at", &view_mixin::template at<runir::kr::features::RelationTag>, urd::arg<"arg">>,
                              urd::function<"at", &view_mixin::template at<runir::kr::features::BooleanTag>, urd::arg<"arg">>,
                              urd::function<"at", &view_mixin::template at<runir::kr::features::NumericalTag>, urd::arg<"arg">>> {};
    }
};
}  // namespace urd

#endif

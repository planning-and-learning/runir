// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PS_BASE_SKETCH_VIEW_HPP_
#define RUNIR_KR_PS_BASE_SKETCH_VIEW_HPP_

#include "runir/kr/ps/base/declarations.hpp"
#include "runir/kr/ps/base/rule_view.hpp"
#include "runir/kr/ps/base/sketch_data.hpp"

#include <concepts>
#include <cstddef>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>

namespace runir::kr::ps::base
{
/// The syntactic complexity of a sketch (defined in syntactic_complexity.hpp), declared before its view, whose
/// functions() list it.
template<typename C>
std::size_t syntactic_complexity(const urd::index_view<Sketch, C>& view);
}  // namespace runir::kr::ps::base

namespace urd
{
template<typename V>
struct view_mixin<runir::kr::ps::base::Sketch, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto boolean_features() const noexcept { return self().template member<&urd::record_of<V>::boolean_features>(); }

    auto numerical_features() const noexcept { return self().template member<&urd::record_of<V>::numerical_features>(); }

    auto rules() const noexcept { return self().template member<&urd::record_of<V>::rules>(); }

    template<typename FeatureTag>
    auto features() const noexcept
    {
        if constexpr (std::same_as<FeatureTag, runir::kr::dl::BooleanTag>)
            return boolean_features();
        else if constexpr (std::same_as<FeatureTag, runir::kr::dl::NumericalTag>)
            return numerical_features();
        else
        {
            static_assert(false, "unhandled feature tag in Sketch::features");
        }
    }

    static constexpr auto functions() noexcept
    {
        // syntactic_complexity() where it is defined: a stored view's (index_view).
        if constexpr (urd::Indexed<V>)
            return urd::Functions<urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::ps::base::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};
}  // namespace urd

#endif

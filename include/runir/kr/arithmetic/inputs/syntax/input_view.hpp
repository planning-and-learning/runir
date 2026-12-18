// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_INPUTS_SYNTAX_INPUT_VIEW_HPP_
#define RUNIR_KR_ARITHMETIC_INPUTS_SYNTAX_INPUT_VIEW_HPP_

#include "runir/kr/arithmetic/inputs/syntax/input_data.hpp"
#include "runir/kr/features/declarations.hpp"

#include <fmt/base.h>
#include <urd/elements/view.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{

template<typename V>
struct view_mixin<runir::kr::arithmetic::inputs::Input, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    /// The numerical feature bound to it, viewed over the features repository (its repository's features()).
    auto feature() const
    {
        return self().context().features().view(
            urd::index<runir::kr::features::Feature<runir::kr::features::NumericalTag>>(self().template member<&urd::record_of<V>::feature>().value));
    }

    /// Whether it is constant for a fixed task (stored: prepare_for_insert).
    [[nodiscard]] bool is_static() const noexcept { return self().template member<&urd::record_of<V>::is_static>(); }

    /// Its identifier: its feature's index (features::InputIdentifier).
    [[nodiscard]] runir::kr::features::InputIdentifier<runir::kr::features::NumericalTag> identifier() const
    { return self().template member<&urd::record_of<V>::feature>(); }

    static constexpr auto functions() noexcept { return urd::Functions<urd::function<"identifier", &view_mixin::identifier>> {}; }
};

}  // namespace urd

/// An input: the feature bound to it, as an expression reads it. Defined in src/kr/arithmetic/syntax/formatter.cpp.
template<>
struct fmt::formatter<runir::kr::arithmetic::inputs::InputView> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::arithmetic::inputs::InputView& value, fmt::format_context& context) const;
};

#endif

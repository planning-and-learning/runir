// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_INPUTS_SYNTAX_INPUT_VIEW_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_INPUTS_SYNTAX_INPUT_VIEW_HPP_

#include "runir/kr/description_logic/inputs/syntax/input_data.hpp"
#include "runir/kr/features/declarations.hpp"

#include <fmt/base.h>
#include <urd/elements/view.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{
template<runir::kr::description_logic::CategoryTag Category, typename V>
struct view_mixin<runir::kr::description_logic::inputs::Input<Category>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    /// The relation feature bound to it, viewed over the features repository (its repository's features()).
    auto feature() const
    {
        return self().context().features().view(
            urd::index<runir::kr::features::Feature<runir::kr::features::RelationTag>>(self().template member<&urd::record_of<V>::feature>().value));
    }

    /// Its identifier: its feature's index (features::InputIdentifier).
    [[nodiscard]] runir::kr::features::InputIdentifier<runir::kr::features::RelationTag> identifier() const
    { return self().template member<&urd::record_of<V>::feature>(); }

    static constexpr auto functions() noexcept { return urd::Functions<urd::function<"identifier", &view_mixin::identifier>> {}; }
};
}  // namespace urd

/// An input: the feature bound to it, as an expression reads it. Defined in src/kr/description_logic/syntax/formatter.cpp.
template<runir::kr::description_logic::CategoryTag Category>
struct fmt::formatter<runir::kr::description_logic::inputs::InputView<Category>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::description_logic::inputs::InputView<Category>& value, fmt::format_context& context) const;
};

#endif

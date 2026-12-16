// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_SYNTAX_ARGUMENT_VIEW_HPP_
#define RUNIR_KR_INDEXICALS_SYNTAX_ARGUMENT_VIEW_HPP_

#include "runir/kr/indexicals/syntax/argument_data.hpp"

#include <concepts>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{
template<runir::kr::features::FeatureTag Category, typename V>
struct view_mixin<runir::kr::indexicals::Argument<Category>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    const auto& name() const noexcept { return self().template member<&urd::record_of<V>::name>(); }

    /// A relation argument's arity.
    auto arity() const noexcept
        requires std::same_as<Category, runir::kr::features::RelationTag>
    { return self().template member<&urd::record_of<V>::arity>(); }

    auto identifier() const noexcept { return self().template member<&urd::record_of<V>::identifier>(); }
};
}  // namespace urd

/// A call argument: its name. Defined in src/kr/indexicals/syntax/formatter.cpp.
template<runir::kr::features::FeatureTag Category>
struct fmt::formatter<urd::index_view<runir::kr::indexicals::Argument<Category>, runir::kr::indexicals::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::indexicals::Argument<Category>, runir::kr::indexicals::Repository>& value, fmt::format_context& context) const;
};

#endif

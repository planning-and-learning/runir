// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_FEATURE_VIEW_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_FEATURE_VIEW_HPP_

#include "runir/kr/features/declarations.hpp"

#include <concepts>
#include <cstddef>
#include <fmt/base.h>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::kr::features
{
/// The syntactic complexity of a feature (defined in syntactic_complexity.hpp), declared before its view, whose
/// functions() list it.
template<runir::kr::features::FeatureTag FeatureTag, typename C>
std::size_t syntactic_complexity(const urd::index_view<Feature<FeatureTag>, C>& view);

/// The arity of a relation feature's tuples (defined in arity.hpp), listed by its view's functions() likewise.
template<typename C>
std::size_t arity(const urd::index_view<Feature<RelationTag>, C>& view);
}  // namespace runir::kr::features

namespace urd
{
template<runir::kr::features::FeatureTag FeatureTag, typename V>
struct view_mixin<runir::kr::features::Feature<FeatureTag>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto variant() const noexcept { return self().template member<&urd::record_of<V>::variant>(); }

    const auto& symbol() const noexcept { return self().template member<&urd::record_of<V>::symbol>(); }

    [[nodiscard]] bool is_static() const noexcept { return self().template member<&urd::record_of<V>::is_static>(); }

    static constexpr auto functions() noexcept
    {
        // syntactic_complexity() and a relation feature's arity() where they are defined: a stored view's (index_view).
        if constexpr (urd::Indexed<V> && std::same_as<FeatureTag, runir::kr::features::RelationTag>)
            return urd::Functions<urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::features::syntactic_complexity)>,
                                  urd::function<"arity", static_cast<std::size_t (*)(const V&)>(&runir::kr::features::arity)>> {};
        else if constexpr (urd::Indexed<V>)
            return urd::Functions<urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::features::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};
}  // namespace urd

/// A feature, one section per line: (:boolean (:symbol s) (:expression e)). Defined in src/kr/features/syntax/formatter.cpp.
template<runir::kr::features::FeatureTag Category>
struct fmt::formatter<runir::kr::features::FeatureView<Category>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::features::FeatureView<Category>& value, fmt::format_context& context) const;
};

#endif

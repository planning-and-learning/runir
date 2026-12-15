// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_DL_SYNTAX_FEATURE_VIEW_HPP_
#define RUNIR_KR_FEATURES_DL_SYNTAX_FEATURE_VIEW_HPP_

#include "runir/kr/dl/syntax/query_view.hpp"
#include "runir/kr/dl/semantics/constructor_view.hpp"
#include "runir/kr/features/dl/syntax/feature_data.hpp"

#include <cstddef>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>

namespace runir::kr::features::dl
{
/// The syntactic complexity of a concrete (DL) feature, its DL feature's (defined in syntactic_complexity.hpp),
/// declared before its view, whose functions() list it.
template<runir::kr::features::FeatureTag FeatureTag, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<FeatureTag>, C>& view);
}  // namespace runir::kr::features::dl

namespace urd
{
template<runir::kr::features::FeatureTag FeatureTag, typename V>
struct view_mixin<runir::kr::features::dl::ConcreteFeature<FeatureTag>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto feature() const noexcept { return self().template member<&urd::record_of<V>::feature>(); }

    const auto& symbol() const noexcept { return self().template member<&urd::record_of<V>::symbol>(); }

    static constexpr auto functions() noexcept
    {
        // syntactic_complexity() where it is defined: a stored view's (index_view).
        if constexpr (urd::Indexed<V>)
            return urd::Functions<urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::features::dl::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};
}  // namespace urd

#endif

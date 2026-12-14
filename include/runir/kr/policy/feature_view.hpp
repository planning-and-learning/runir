// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_FEATURE_VIEW_HPP_
#define RUNIR_KR_POLICY_FEATURE_VIEW_HPP_

#include "runir/kr/policy/declarations.hpp"
#include "runir/kr/policy/dl/declarations.hpp"

#include <cstddef>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>

namespace runir::kr::policy
{
/// The syntactic complexity of a feature (defined in syntactic_complexity.hpp), declared before its view, whose
/// functions() list it.
template<runir::kr::policy::dl::FeatureTag FeatureTag, typename C>
std::size_t syntactic_complexity(const urd::index_view<Feature<FeatureTag>, C>& view);
}  // namespace runir::kr::policy

namespace urd
{
template<runir::kr::policy::dl::FeatureTag FeatureTag, typename V>
struct view_mixin<runir::kr::policy::Feature<FeatureTag>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto variant() const noexcept { return self().template member<&urd::record_of<V>::variant>(); }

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

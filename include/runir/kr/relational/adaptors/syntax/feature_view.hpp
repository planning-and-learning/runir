// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_ADAPTORS_SYNTAX_FEATURE_VIEW_HPP_
#define RUNIR_KR_RELATIONAL_ADAPTORS_SYNTAX_FEATURE_VIEW_HPP_

#include "runir/kr/relational/adaptors/syntax/feature_data.hpp"
#include "runir/kr/relational/expression/syntax/inputs.hpp"
#include "runir/kr/relational/expression/syntax/query_view.hpp"

#include <concepts>
#include <cstddef>
#include <urd/elements/view.hpp>

namespace runir::kr::relational::adaptors
{
/// The syntactic complexity of a relational feature (defined below), declared before its view, whose functions() list
/// it.
template<QueryCategory Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& view);
}  // namespace runir::kr::relational::adaptors

namespace urd
{

template<runir::kr::relational::adaptors::QueryCategory Category, typename V>
struct view_mixin<runir::kr::relational::adaptors::ConcreteFeature<Category>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    /// Its query.
    auto query() const noexcept { return self().template member<&urd::record_of<V>::query>(); }

    static constexpr auto functions() noexcept
    {
        // syntactic_complexity() where it is defined: a stored view's (index_view).
        if constexpr (urd::Indexed<V>)
            return urd::Functions<
                urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::relational::adaptors::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

}  // namespace urd

namespace runir::kr::relational::adaptors
{

/// The syntactic complexity of a relational feature: its query's.
template<QueryCategory Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& view)
{ return runir::kr::relational::expression::syntactic_complexity(view.query()); }

/// The arity of a relational relation feature: its query's number of columns.
template<typename C>
std::size_t arity(const urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, C>& view)
{ return runir::kr::relational::expression::schema_of(view.query()).size(); }

/// Calls `visit` with the feature each input of a relational feature is bound to.
template<QueryCategory Category, typename C, typename Visit>
void for_each_bound_feature(urd::index_view<ConcreteFeature<Category>, C> feature, Visit&& visit)
{
    runir::kr::relational::expression::for_each_input(feature.query(), [&](auto input) { visit(input.feature()); });
}

}  // namespace runir::kr::relational::adaptors

#endif

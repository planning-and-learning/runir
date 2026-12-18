// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_OUTPUTS_SYNTAX_FEATURE_VIEW_HPP_
#define RUNIR_KR_RELATIONAL_OUTPUTS_SYNTAX_FEATURE_VIEW_HPP_

#include "runir/kr/relational/outputs/syntax/feature_data.hpp"
#include "runir/kr/relational/inputs/syntax/inputs.hpp"
#include "runir/kr/relational/expression/syntax/query_view.hpp"

#include <concepts>
#include <cstddef>
#include <urd/elements/view.hpp>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::kr::relational::outputs
{
/// The syntactic complexity of a relational feature (defined below), declared before its view, whose functions() list
/// it.
template<OutputCategory Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& view);
}  // namespace runir::kr::relational::outputs

namespace urd
{

template<runir::kr::relational::outputs::OutputCategory Category, typename V>
struct view_mixin<runir::kr::relational::outputs::ConcreteFeature<Category>, V>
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
                urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::relational::outputs::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};

}  // namespace urd

namespace runir::kr::relational::outputs
{

/// The syntactic complexity of a relational feature: its query's.
template<OutputCategory Category, typename C>
std::size_t syntactic_complexity(const urd::index_view<ConcreteFeature<Category>, C>& view)
{ return runir::kr::relational::expression::syntactic_complexity(view.query()); }

/// The arity of a relational relation feature: its query's number of columns.
template<typename C>
std::size_t arity(const urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, C>& view)
{ return runir::kr::relational::expression::schema_of(view.query()).size(); }

/// Calls `visit(input)` with each input its query reads.
template<OutputCategory Category, typename C, typename Visit>
void for_each_input(urd::index_view<ConcreteFeature<Category>, C> feature, Visit&& visit)
{ runir::kr::relational::inputs::for_each_input(feature.query(), visit); }

/// Whether a relational feature is static: its query's (stored on the query, its inputs as their bound features).
template<OutputCategory Category, typename C>
bool is_static(urd::index_view<ConcreteFeature<Category>, C> feature)
{ return feature.query().is_static(); }

}  // namespace runir::kr::relational::outputs

/// A relational feature: its query. Defined in src/kr/relational/expression/syntax/formatter.cpp.
template<runir::kr::relational::outputs::OutputCategory Category>
struct fmt::formatter<urd::index_view<runir::kr::relational::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::relational::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>& value, fmt::format_context& context) const;
};

#endif

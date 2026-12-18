// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_CLASSIFIER_SYNTAX_CLASSIFIER_VIEW_HPP_
#define RUNIR_KR_CLASSIFIER_SYNTAX_CLASSIFIER_VIEW_HPP_

#include "runir/kr/classifier/syntax/classifier_data.hpp"
#include "runir/kr/datalog/outputs/syntax/feature_view.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/indexicals/outputs/syntax/feature_view.hpp"
#include "runir/kr/measures/outputs/syntax/feature_view.hpp"
#include "runir/kr/relational/outputs/syntax/feature_view.hpp"

#include <cstddef>
#include <fmt/base.h>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/formalism/declarations.hpp>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace runir::kr::classifier
{
/// The syntactic complexity of a classifier (defined in syntactic_complexity.hpp), declared before its view, whose
/// functions() list it.
template<typename C>
std::size_t syntactic_complexity(const urd::index_view<Classifier, C>& view);
}  // namespace runir::kr::classifier

namespace urd
{
template<typename V>
struct view_mixin<runir::kr::classifier::ClassifierLiteral, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto feature() const noexcept { return self().template member<&urd::record_of<V>::feature>(); }

    auto polarity() const noexcept { return self().template member<&urd::record_of<V>::polarity>(); }
};

template<typename V>
struct view_mixin<runir::kr::classifier::ClassifierClause, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto literals() const noexcept { return self().template member<&urd::record_of<V>::literals>(); }
};

template<typename V>
struct view_mixin<runir::kr::classifier::Classifier, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    const auto& symbol() const noexcept { return self().template member<&urd::record_of<V>::symbol>(); }

    auto features() const noexcept { return self().template member<&urd::record_of<V>::features>(); }

    auto clauses() const noexcept { return self().template member<&urd::record_of<V>::clauses>(); }

    static constexpr auto functions() noexcept
    {
        // syntactic_complexity() where it is defined: a stored view's (index_view).
        if constexpr (urd::Indexed<V>)
            return urd::Functions<
                urd::function<"syntactic_complexity", static_cast<std::size_t (*)(const V&)>(&runir::kr::classifier::syntactic_complexity)>> {};
        else
            return urd::Functions<> {};
    }
};
}  // namespace urd

/// A classifier literal: its feature's symbol, or (not symbol).
template<>
struct fmt::formatter<runir::kr::classifier::ClassifierLiteralView> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::classifier::ClassifierLiteralView& value, fmt::format_context& context) const;
};

/// A classifier clause: (and literals...).
template<>
struct fmt::formatter<runir::kr::classifier::ClassifierClauseView> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::classifier::ClassifierClauseView& value, fmt::format_context& context) const;
};

/// A classifier: (:classifier (:symbol s) (:features ...) (:expression (or clauses...))), one section per line, indented by 4 spaces per level.
template<>
struct fmt::formatter<runir::kr::classifier::ClassifierView> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const runir::kr::classifier::ClassifierView& value, fmt::format_context& context) const;
};

#endif

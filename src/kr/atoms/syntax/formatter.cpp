// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/atoms/outputs/syntax/feature_view.hpp"
#include "runir/kr/atoms/syntax/atom_view.hpp"
#include "runir/kr/atoms/syntax/repository.hpp"
#include "runir/kr/features/categories.hpp"
#include "runir/kr/features/syntax/repository.hpp"

#include <fmt/format.h>
#include <string_view>
#include <variant>

template<typename Tag>
fmt::format_context::iterator fmt::formatter<runir::kr::atoms::AtomView<Tag>>::format(const runir::kr::atoms::AtomView<Tag>& value,
                                                                                         fmt::format_context& context) const
{
    if constexpr (runir::kr::atoms::is_atomic_state_tag_v<Tag>)
        return fmt::format_to(context.out(), "({} \"{}\")", runir::kr::atoms::AtomicStateSyntaxTag::keyword, std::string_view(value.predicate().name()));
    else
        return fmt::format_to(context.out(),
                              "({} \"{}\" {})",
                              runir::kr::atoms::AtomicGoalSyntaxTag::keyword,
                              std::string_view(value.predicate().name()),
                              runir::kr::features::truth_value_keyword(value.polarity()));
}

template<runir::kr::atoms::outputs::OutputCategory Category>
fmt::format_context::iterator fmt::formatter<runir::kr::atoms::outputs::ConcreteFeatureView<Category>>::format(const runir::kr::atoms::outputs::ConcreteFeatureView<Category>& value,
                                                                                         fmt::format_context& context) const
{ return std::visit([&](auto atom) { return fmt::format_to(context.out(), "{}", atom); }, value.expression()); }

template struct fmt::formatter<runir::kr::atoms::AtomView<runir::kr::atoms::AtomicStateTag<tyr::formalism::StaticTag>>>;
template struct fmt::formatter<runir::kr::atoms::AtomView<runir::kr::atoms::AtomicStateTag<tyr::formalism::FluentTag>>>;
template struct fmt::formatter<runir::kr::atoms::AtomView<runir::kr::atoms::AtomicStateTag<tyr::formalism::DerivedTag>>>;
template struct fmt::formatter<runir::kr::atoms::AtomView<runir::kr::atoms::AtomicGoalTag<tyr::formalism::StaticTag>>>;
template struct fmt::formatter<runir::kr::atoms::AtomView<runir::kr::atoms::AtomicGoalTag<tyr::formalism::FluentTag>>>;
template struct fmt::formatter<runir::kr::atoms::AtomView<runir::kr::atoms::AtomicGoalTag<tyr::formalism::DerivedTag>>>;
template struct fmt::formatter<runir::kr::atoms::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>>;

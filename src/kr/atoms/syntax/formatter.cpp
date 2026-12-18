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
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::atoms::Atom<Tag>, runir::kr::atoms::Repository>>::format(const urd::index_view<runir::kr::atoms::Atom<Tag>, runir::kr::atoms::Repository>& value,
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
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::atoms::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>>::format(const urd::index_view<runir::kr::atoms::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>& value,
                                                                                         fmt::format_context& context) const
{ return std::visit([&](auto atom) { return fmt::format_to(context.out(), "{}", atom); }, value.expression()); }

template struct fmt::formatter<urd::index_view<runir::kr::atoms::Atom<runir::kr::atoms::AtomicStateTag<tyr::formalism::StaticTag>>, runir::kr::atoms::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::atoms::Atom<runir::kr::atoms::AtomicStateTag<tyr::formalism::FluentTag>>, runir::kr::atoms::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::atoms::Atom<runir::kr::atoms::AtomicStateTag<tyr::formalism::DerivedTag>>, runir::kr::atoms::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::atoms::Atom<runir::kr::atoms::AtomicGoalTag<tyr::formalism::StaticTag>>, runir::kr::atoms::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::atoms::Atom<runir::kr::atoms::AtomicGoalTag<tyr::formalism::FluentTag>>, runir::kr::atoms::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::atoms::Atom<runir::kr::atoms::AtomicGoalTag<tyr::formalism::DerivedTag>>, runir::kr::atoms::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::atoms::outputs::ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>>;

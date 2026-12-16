// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/indexicals/syntax/register_view.hpp"

#include "runir/kr/indexicals/outputs/syntax/feature_view.hpp"
#include "runir/kr/indexicals/syntax/argument_view.hpp"
#include "runir/kr/indexicals/syntax/repository.hpp"
#include "runir/kr/features/syntax/repository.hpp"

#include <concepts>
#include <fmt/format.h>
#include <string_view>
#include <variant>

fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::indexicals::Register, runir::kr::indexicals::Repository>>::format(const urd::index_view<runir::kr::indexicals::Register, runir::kr::indexicals::Repository>& value,
                                                                                                 fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", std::string_view(value.name())); }

template<runir::kr::features::FeatureTag Category>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::indexicals::Argument<Category>, runir::kr::indexicals::Repository>>::format(const urd::index_view<runir::kr::indexicals::Argument<Category>, runir::kr::indexicals::Repository>& value,
                                                                                                 fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", std::string_view(value.name())); }

template<runir::kr::indexicals::outputs::OutputCategory Category>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::indexicals::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>>::format(const urd::index_view<runir::kr::indexicals::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>& value,
                                                                                                 fmt::format_context& context) const
{ return std::visit(
        [&]<typename Reference>(Reference reference)
        {
            constexpr auto keyword = std::same_as<typename Reference::value_type, runir::kr::indexicals::Register> ? runir::kr::indexicals::RegisterSyntaxTag::keyword
                                                                                                             : runir::kr::indexicals::ArgumentSyntaxTag::keyword;
            return fmt::format_to(context.out(), "({} {})", keyword, reference);
        },
        value.reference()); }

// Each record of the indexicals repository, and the indexical features.
template struct fmt::formatter<urd::index_view<runir::kr::indexicals::Register, runir::kr::indexicals::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::indexicals::Argument<runir::kr::features::RelationTag>, runir::kr::indexicals::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::indexicals::Argument<runir::kr::features::BooleanTag>, runir::kr::indexicals::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::indexicals::Argument<runir::kr::features::NumericalTag>, runir::kr::indexicals::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::indexicals::outputs::ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::indexicals::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::indexicals::outputs::ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>>;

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

fmt::format_context::iterator fmt::formatter<runir::kr::indexicals::RegisterView>::format(const runir::kr::indexicals::RegisterView& value,
                                                                                                 fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", std::string_view(value.name())); }

template<runir::kr::features::FeatureTag Category>
fmt::format_context::iterator fmt::formatter<runir::kr::indexicals::ArgumentView<Category>>::format(const runir::kr::indexicals::ArgumentView<Category>& value,
                                                                                                 fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", std::string_view(value.name())); }

template<runir::kr::indexicals::outputs::OutputCategory Category>
fmt::format_context::iterator fmt::formatter<runir::kr::indexicals::outputs::ConcreteFeatureView<Category>>::format(const runir::kr::indexicals::outputs::ConcreteFeatureView<Category>& value,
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
template struct fmt::formatter<runir::kr::indexicals::RegisterView>;
template struct fmt::formatter<runir::kr::indexicals::ArgumentView<runir::kr::features::RelationTag>>;
template struct fmt::formatter<runir::kr::indexicals::ArgumentView<runir::kr::features::BooleanTag>>;
template struct fmt::formatter<runir::kr::indexicals::ArgumentView<runir::kr::features::NumericalTag>>;
template struct fmt::formatter<runir::kr::indexicals::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>>;
template struct fmt::formatter<runir::kr::indexicals::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>>;
template struct fmt::formatter<runir::kr::indexicals::outputs::ConcreteFeatureView<runir::kr::features::NumericalTag>>;

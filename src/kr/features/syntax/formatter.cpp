// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/features/syntax/formatter.hpp"

#include "runir/kr/description_logic/declarations_instantiations.hpp"
#include "runir/kr/features/languages_syntax.hpp"
#include "runir/kr/features/syntax/repository.hpp"

#include <fmt/format.h>
#include <string_view>
#include <tyr/formalism/declarations_instantiations.hpp>
#include <urd/format.hpp>
#include <urd/out_of_line_instantiations.hpp>
#include <variant>
#include <yggdrasil/formatting/cista_formatters.hpp>

namespace features = runir::kr::features;

template<features::FeatureTag Category>
fmt::format_context::iterator
fmt::formatter<urd::index_view<features::Feature<Category>, features::Repository>>::format(const urd::index_view<features::Feature<Category>, features::Repository>& value,
                                                                                           fmt::format_context& context) const
{
    auto out = fmt::format_to(context.out(), "(:{}", Category::keyword);
    {
        const auto deeper = urd::scoped_indent();
        out = fmt::format_to(out, "{}(:symbol {})", urd::new_line(), value.symbol());
        out = std::visit(
            [&]<typename Concrete>(Concrete concrete)
            { return fmt::format_to(out, "{}(:{} {})", urd::new_line(), features::LanguageOf<typename Concrete::value_type>::section, concrete); },
            value.variant());
    }
    return fmt::format_to(out, "{})", urd::new_line());
}

template<features::FeatureTag Category>
fmt::format_context::iterator
fmt::formatter<std::pair<urd::index_view<features::Feature<Category>, features::Repository>, features::ExpressionFormatting>>::format(
    const std::pair<urd::index_view<features::Feature<Category>, features::Repository>, features::ExpressionFormatting>& value,
    fmt::format_context& context) const
{
    const auto& feature = value.first;
    if (!std::string_view(feature.symbol()).empty())
        return fmt::format_to(context.out(), "(:{} {})", Category::keyword, std::string_view(feature.symbol()));
    return std::visit([&](auto concrete) { return fmt::format_to(context.out(), "{}", concrete); }, feature.variant());
}

// The features over the features repository.
template struct fmt::formatter<urd::index_view<features::Feature<features::RelationTag>, features::Repository>>;
template struct fmt::formatter<urd::index_view<features::Feature<features::BooleanTag>, features::Repository>>;
template struct fmt::formatter<urd::index_view<features::Feature<features::NumericalTag>, features::Repository>>;
template struct fmt::formatter<std::pair<urd::index_view<features::Feature<features::RelationTag>, features::Repository>, features::ExpressionFormatting>>;
template struct fmt::formatter<std::pair<urd::index_view<features::Feature<features::BooleanTag>, features::Repository>, features::ExpressionFormatting>>;
template struct fmt::formatter<std::pair<urd::index_view<features::Feature<features::NumericalTag>, features::Repository>, features::ExpressionFormatting>>;

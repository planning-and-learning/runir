// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/features/syntax/formatter.hpp"

#include "runir/kr/features/syntax/repository.hpp"
#include "runir/kr/relational/expression/declarations_instantiations.hpp"
#include "runir/kr/relational/expression/syntax/query_view.hpp"
#include "runir/kr/relational/expression/syntax/repository.hpp"
#include "runir/kr/relational/inputs/syntax/input_view.hpp"
#include "runir/kr/relational/outputs/syntax/feature_view.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <fmt/format.h>
#include <fmt/ranges.h>
#include <string_view>
#include <tyr/formalism/declarations_instantiations.hpp>
#include <tyr/formalism/planning/formatter.hpp>
#include <urd/format.hpp>
#include <urd/out_of_line_instantiations.hpp>
#include <yggdrasil/formatting/cista_formatters.hpp>

namespace expression = runir::kr::relational::expression;

// The writers of the repository's builders and their views, and the comparisons and hashes of the builders
// (urd::out_of_line: runir/kr/relational/expression/declarations.hpp).
// NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
static_assert(boost::mp11::mp_size<urd::out_of_line<expression::Repository>::kinds>::value == 18);
URD_OUT_OF_LINE_KINDS(expression::Repository, 0, 18)

fmt::format_context::iterator fmt::formatter<expression::QueryColumnView>::format(const expression::QueryColumnView& value, fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", value.name()); }

template<typename Tag>
fmt::format_context::iterator fmt::formatter<expression::QueryView<Tag>>::format(const expression::QueryView<Tag>& value, fmt::format_context& context) const
{
    if constexpr (std::same_as<Tag, void>)
        return fmt::format_to(context.out(), "{}", value.variant());
    else
    {
        // (keyword components...), each component after a space; a list of columns as (column column ...).
        auto out = context.out();
        const auto write = [&out](std::string_view keyword, const auto&... components)
        {
            out = fmt::format_to(out, "({}", keyword);
            ((out = fmt::format_to(out, " {}", components)), ...);
            out = fmt::format_to(out, ")");
            return out;
        };
        const auto columns = [](auto range) { return fmt::format("({})", fmt::join(range, " ")); };

        if constexpr (expression::QueryInputTag<Tag>)
        {
            return write(Tag::keyword, columns(value.columns()), value.input());
        }
        else if constexpr (std::same_as<Tag, expression::QueryProjectTag> || std::same_as<Tag, expression::QueryRenameTag>)
            return write(Tag::keyword, columns(value.columns()), value.operand());
        else if constexpr (std::same_as<Tag, expression::QuerySelectEqualTag>)
            return write(Tag::keyword, value.left_column(), value.right_column(), value.operand());
        else if constexpr (std::same_as<Tag, expression::QuerySelectValueTag>)
            return write(Tag::keyword, value.column(), fmt::format("{:?}", value.object().name().view()), value.operand());
        else if constexpr (std::same_as<Tag, expression::QueryJoinTag> || std::same_as<Tag, expression::QueryUnionTag>
                           || std::same_as<Tag, expression::QueryDifferenceTag>)
            return write(Tag::keyword, value.left_operand(), value.right_operand());
        else if constexpr (std::same_as<Tag, expression::QueryGenericJoinTag>)
            return write(Tag::keyword, columns(value.variable_order()), columns(value.output_order()), fmt::format("{}", fmt::join(value.args(), " ")));
        else if constexpr (std::same_as<Tag, expression::QueryEmptyTag>)
            return write(Tag::keyword, columns(value.columns()));
        else
            static_assert(false, "unhandled query constructor tag");
    }
}

// Query<> and each query constructor tag (expression::QueryConstructorTags).
template struct fmt::formatter<expression::QueryView<>>;
template struct fmt::formatter<expression::QueryView<expression::InputTag<runir::kr::features::RelationTag>>>;
template struct fmt::formatter<expression::QueryView<expression::InputTag<runir::kr::features::BooleanTag>>>;
template struct fmt::formatter<expression::QueryView<expression::InputTag<runir::kr::features::NumericalTag>>>;
template struct fmt::formatter<expression::QueryView<expression::QueryJoinTag>>;
template struct fmt::formatter<expression::QueryView<expression::QueryProjectTag>>;
template struct fmt::formatter<expression::QueryView<expression::QueryRenameTag>>;
template struct fmt::formatter<expression::QueryView<expression::QuerySelectEqualTag>>;
template struct fmt::formatter<expression::QueryView<expression::QuerySelectValueTag>>;
template struct fmt::formatter<expression::QueryView<expression::QueryUnionTag>>;
template struct fmt::formatter<expression::QueryView<expression::QueryDifferenceTag>>;
template struct fmt::formatter<expression::QueryView<expression::QueryGenericJoinTag>>;
template struct fmt::formatter<expression::QueryView<expression::QueryEmptyTag>>;

template<runir::kr::features::FeatureTag Category>
fmt::format_context::iterator
fmt::formatter<runir::kr::relational::inputs::InputView<Category>>::format(const runir::kr::relational::inputs::InputView<Category>& value,
                                                                           fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", std::pair { value.feature(), runir::kr::features::ExpressionFormatting {} }); }

template<runir::kr::relational::outputs::OutputCategory Category>
fmt::format_context::iterator fmt::formatter<runir::kr::relational::outputs::ConcreteFeatureView<Category>>::format(
    const runir::kr::relational::outputs::ConcreteFeatureView<Category>& value,
    fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", value.query()); }

// The inputs of each category, and the relational features.
template struct fmt::formatter<runir::kr::relational::inputs::InputView<runir::kr::features::RelationTag>>;
template struct fmt::formatter<runir::kr::relational::inputs::InputView<runir::kr::features::BooleanTag>>;
template struct fmt::formatter<runir::kr::relational::inputs::InputView<runir::kr::features::NumericalTag>>;
template struct fmt::formatter<runir::kr::relational::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>>;

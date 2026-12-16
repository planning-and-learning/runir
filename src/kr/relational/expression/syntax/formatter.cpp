// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/relational/expression/syntax/query_view.hpp"

#include "runir/kr/relational/expression/declarations_instantiations.hpp"
#include "runir/kr/relational/expression/syntax/repository.hpp"
#include "runir/kr/features/syntax/repository.hpp"
#include "runir/kr/features/syntax/formatter.hpp"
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
static_assert(boost::mp11::mp_size<urd::out_of_line<expression::Repository>::kinds>::value == 23);
URD_OUT_OF_LINE_KINDS(expression::Repository, 0, 23)

fmt::format_context::iterator fmt::formatter<urd::index_view<expression::QueryColumn, expression::Repository>>::format(
    const urd::index_view<expression::QueryColumn, expression::Repository>& value,
    fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", value.name()); }

template<typename Tag>
fmt::format_context::iterator fmt::formatter<urd::index_view<expression::Query<Tag>, expression::Repository>>::format(
    const urd::index_view<expression::Query<Tag>, expression::Repository>& value,
    fmt::format_context& context) const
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

        if constexpr (expression::is_atomic_state_tag_v<Tag>)
            return write(Tag::keyword, fmt::format("{:?}", value.predicate().name().view()), columns(value.columns()));
        else if constexpr (expression::is_atomic_goal_tag_v<Tag>)
            return write(Tag::keyword,
                         fmt::format("{:?}", value.predicate().name().view()),
                         runir::kr::features::truth_value_keyword(value.polarity()),
                         columns(value.columns()));
        else if constexpr (expression::QueryInputTag<Tag>)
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
template struct fmt::formatter<urd::index_view<expression::Query<>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::AtomicStateTag<tyr::formalism::StaticTag>>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::AtomicStateTag<tyr::formalism::FluentTag>>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::AtomicStateTag<tyr::formalism::DerivedTag>>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::AtomicGoalTag<tyr::formalism::StaticTag>>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::AtomicGoalTag<tyr::formalism::FluentTag>>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::AtomicGoalTag<tyr::formalism::DerivedTag>>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::InputTag<runir::kr::features::RelationTag>>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::InputTag<runir::kr::features::BooleanTag>>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::InputTag<runir::kr::features::NumericalTag>>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::QueryJoinTag>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::QueryProjectTag>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::QueryRenameTag>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::QuerySelectEqualTag>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::QuerySelectValueTag>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::QueryUnionTag>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::QueryDifferenceTag>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::QueryGenericJoinTag>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<expression::Query<expression::QueryEmptyTag>, expression::Repository>>;

template<runir::kr::features::FeatureTag Category>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::relational::inputs::Input<Category>, expression::Repository>>::format(
    const urd::index_view<runir::kr::relational::inputs::Input<Category>, expression::Repository>& value,
    fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", std::pair { value.feature(), runir::kr::features::ExpressionFormatting {} }); }

template<runir::kr::relational::outputs::OutputCategory Category>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::relational::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>>::format(
    const urd::index_view<runir::kr::relational::outputs::ConcreteFeature<Category>, runir::kr::features::Repository>& value,
    fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", value.query()); }

// The inputs of each category, and the relational features.
template struct fmt::formatter<urd::index_view<runir::kr::relational::inputs::Input<runir::kr::features::RelationTag>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::relational::inputs::Input<runir::kr::features::BooleanTag>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::relational::inputs::Input<runir::kr::features::NumericalTag>, expression::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::relational::outputs::ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::relational::outputs::ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>>;

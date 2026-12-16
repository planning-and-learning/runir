// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/features/syntax/formatter.hpp"

#include "runir/kr/description_logic/declarations_instantiations.hpp"
#include "runir/kr/description_logic/semantics/formatter.hpp"
#include "runir/kr/description_logic/adaptors/syntax/feature_view.hpp"
#include "runir/kr/datalog/adaptors/syntax/program_view.hpp"
#include "runir/kr/measures/adaptors/syntax/feature_view.hpp"
#include "runir/kr/arithmetic/adaptors/syntax/feature_view.hpp"
#include "runir/kr/propositional/adaptors/syntax/feature_view.hpp"
#include "runir/kr/relational/adaptors/syntax/feature_view.hpp"
#include "runir/kr/relational/expression/syntax/formatter.hpp"
#include <fmt/ranges.h>
#include "runir/kr/indexicals/adaptors/syntax/feature_view.hpp"
#include "runir/kr/indexicals/adaptors/syntax/text.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/policy/syntax/repository.hpp"

#include <algorithm>
#include <fmt/format.h>
#include <optional>
#include <stdexcept>
#include <string>
#include <tyr/formalism/declarations_instantiations.hpp>
#include <urd/format.hpp>
#include <urd/out_of_line_instantiations.hpp>
#include <variant>
#include <yggdrasil/formatting/cista_formatters.hpp>

namespace
{

template<runir::kr::features::FeatureTag FeatureTag, typename C>
std::string expression_text(const urd::index_view<runir::kr::features::Feature<FeatureTag>, C>& feature);

/// A DL concept or role input bound to an anonymous relational feature over a projection, as it is written: (c_project x Q)
/// or (r_project x y Q); none for another feature.
template<runir::kr::description_logic::CategoryTag Category, typename C>
std::optional<std::string> projection_text(const urd::index_view<runir::kr::features::Feature<runir::kr::features::feature_category_t<Category>>, C>& feature)
{
    if constexpr (runir::kr::description_logic::ConceptOrRoleTag<Category>)
    {
        if (!std::string_view(feature.symbol()).empty())
            return std::nullopt;
        return std::visit(
            [&]<typename Concrete>(Concrete concrete) -> std::optional<std::string>
            {
                if constexpr (std::same_as<typename Concrete::value_type, runir::kr::relational::adaptors::ConcreteFeature<runir::kr::features::RelationTag>>)
                    return std::visit(
                        [&]<typename Query>(Query query) -> std::optional<std::string>
                        {
                            if constexpr (std::same_as<urd::view_kind_t<Query>,
                                                       runir::kr::relational::expression::Query<runir::kr::relational::expression::QueryProjectTag>>)
                                return fmt::format("({} {} {})",
                                                   std::same_as<Category, runir::kr::description_logic::ConceptTag>
                                                       ? runir::kr::relational::expression::ConceptProjectSyntaxTag::keyword
                                                       : runir::kr::relational::expression::RoleProjectSyntaxTag::keyword,
                                                   fmt::join(query.columns(), " "),
                                                   query.operand());
                            else
                                return std::nullopt;
                        },
                        concrete.query().variant());
                else
                    return std::nullopt;
            },
            feature.variant());
    }
    else
        return std::nullopt;
}

/// Prints a DL input of `Category` as the feature of `repository` it is bound to (expression_text; a projection as it is
/// written).
template<runir::kr::description_logic::CategoryTag Category, typename C>
typename runir::kr::description_logic::scoped_input_printer<Category>::Print bound_feature_printer(const C& repository)
{
    return [&repository](runir::kr::description_logic::InputIdentifier<Category> identifier) -> std::string
    {
        using FeatureTag = runir::kr::features::feature_category_t<Category>;
        const auto feature = repository.view(urd::index<runir::kr::features::Feature<FeatureTag>>(identifier.value));
        if (auto projection = projection_text<Category>(feature))
            return std::move(*projection);
        return expression_text(feature);
    };
}

/// Prints a query input of Tag as the feature of `repository` it is bound to (expression_text).
template<runir::kr::relational::expression::QueryInputTag Tag, typename C>
typename runir::kr::relational::expression::scoped_input_printer<Tag>::Print bound_query_input_printer(const C& repository)
{
    return [&repository](runir::kr::relational::expression::InputIdentifier<Tag> identifier) -> std::string
    { return expression_text(repository.view(urd::index<runir::kr::relational::expression::InputFeature<Tag>>(identifier.value))); };
}

/// `print()`, with every DL and query input printed as the feature of `repository` it is bound to: inputs are invisible
/// connectors.
template<typename C, typename Print>
std::string with_bound_inputs(const C& repository, Print&& print)
{
    const auto query_concepts = runir::kr::relational::expression::scoped_input_printer<runir::kr::relational::expression::QueryConceptTag>(
        bound_query_input_printer<runir::kr::relational::expression::QueryConceptTag>(repository));
    const auto query_roles = runir::kr::relational::expression::scoped_input_printer<runir::kr::relational::expression::QueryRoleTag>(
        bound_query_input_printer<runir::kr::relational::expression::QueryRoleTag>(repository));
    const auto query_booleans = runir::kr::relational::expression::scoped_input_printer<runir::kr::relational::expression::QueryBooleanTag>(
        bound_query_input_printer<runir::kr::relational::expression::QueryBooleanTag>(repository));
    const auto query_numericals = runir::kr::relational::expression::scoped_input_printer<runir::kr::relational::expression::QueryNumericalTag>(
        bound_query_input_printer<runir::kr::relational::expression::QueryNumericalTag>(repository));
    const auto concepts = runir::kr::description_logic::scoped_input_printer<runir::kr::description_logic::ConceptTag>(
        bound_feature_printer<runir::kr::description_logic::ConceptTag>(repository));
    const auto roles = runir::kr::description_logic::scoped_input_printer<runir::kr::description_logic::RoleTag>(
        bound_feature_printer<runir::kr::description_logic::RoleTag>(repository));
    return print();
}

/// A measure as an expression reads it: (n_count e).
template<runir::kr::measures::adaptors::MeasureCategory Category, typename C>
std::string measure_text(const urd::index_view<runir::kr::measures::adaptors::ConcreteFeature<Category>, C>& measure)
{ return fmt::format("({} {})", runir::kr::measures::adaptors::MeasureTagOf<Category>::keyword, expression_text(runir::kr::measures::adaptors::operand(measure))); }

/// A propositional or arithmetic expression as it is written: (b_atomic_state "p" true), (b_const true), (n_const 3),
/// (b_not A), (b_and A B), (n_add A B), (n_lt A B); an input as its bound feature (expression_text).
template<typename Expression>
std::string scalar_text(Expression expression)
{
    using Record = urd::view_kind_t<Expression>;
    const auto truth = [](bool value) { return value ? runir::kr::propositional::TrueTag::keyword : runir::kr::propositional::FalseTag::keyword; };
    const auto operand_text = [](auto operand) { return std::visit([](auto view) { return scalar_text(view); }, operand); };
    if constexpr (std::same_as<Record, runir::kr::propositional::Input> || std::same_as<Record, runir::kr::arithmetic::Input>)
        return expression_text(expression.feature());
    else if constexpr (std::same_as<Record, runir::kr::propositional::Constant>)
        return fmt::format("({} {})", runir::kr::propositional::BooleanConstantTag::keyword, truth(expression.value()));
    else if constexpr (std::same_as<Record, runir::kr::arithmetic::Constant>)
        return fmt::format("({} {})", runir::kr::arithmetic::NumericalConstantTag::keyword, expression.value());
    else if constexpr (std::same_as<Record, runir::kr::propositional::Not>)
        return fmt::format("({} {})", runir::kr::propositional::NotTag::keyword, operand_text(expression.operand()));
    else if constexpr (std::same_as<Record, runir::kr::propositional::BinaryOperator<runir::kr::propositional::LogicalOperatorKind>>
                       || std::same_as<Record, runir::kr::propositional::BinaryOperator<runir::kr::propositional::ComparisonOperatorKind>>)
        return fmt::format("({} {} {})",
                           runir::kr::propositional::keyword(expression.operation()),
                           operand_text(expression.left_operand()),
                           operand_text(expression.right_operand()));
    else if constexpr (std::same_as<Record, runir::kr::arithmetic::BinaryOperator<runir::kr::arithmetic::ArithmeticOperatorKind>>
                       || std::same_as<Record, runir::kr::arithmetic::BinaryOperator<runir::kr::propositional::ComparisonOperatorKind>>)
        return fmt::format("({} {} {})",
                           runir::kr::arithmetic::keyword(expression.operation()),
                           operand_text(expression.left_operand()),
                           operand_text(expression.right_operand()));
    else
        return fmt::format("({} \"{}\" {})",
                           runir::kr::description_logic::is_atomic_state_tag_v<typename Record::Tag>
                               ? runir::kr::propositional::AtomicStateSyntaxTag::keyword
                               : runir::kr::propositional::AtomicGoalSyntaxTag::keyword,
                           std::string_view(expression.predicate().name()),
                           truth(expression.polarity()));
}

/// A feature as an expression reads it: a named one (a Datalog head's) by its name, an anonymous one as its
/// expression in its language.
template<runir::kr::features::FeatureTag FeatureTag, typename C>
std::string expression_text(const urd::index_view<runir::kr::features::Feature<FeatureTag>, C>& feature)
{
    if (!std::string_view(feature.symbol()).empty())
        return std::string(feature.symbol());
    return std::visit(
        [&]<typename Concrete>(Concrete concrete) -> std::string
        {
            using Record = typename Concrete::value_type;
            if constexpr (std::same_as<Record, runir::kr::indexicals::adaptors::ConcreteFeature<FeatureTag>>)
                return "(" + runir::kr::indexicals::adaptors::text(concrete) + ")";
            else if constexpr (std::same_as<Record, runir::kr::description_logic::adaptors::ConcreteFeature<FeatureTag>>)
                return with_bound_inputs(feature.context(),
                                         [&] { return std::visit([](auto expression) { return fmt::format("{}", expression); }, concrete.feature()); });
            else if constexpr (runir::kr::features::IsConcreteFeatureOf<runir::kr::features::MeasureTag, Record>::value)
                return measure_text(concrete);
            else if constexpr (runir::kr::features::IsConcreteFeatureOf<runir::kr::features::PropositionalTag, Record>::value
                               || runir::kr::features::IsConcreteFeatureOf<runir::kr::features::ArithmeticTag, Record>::value)
                return std::visit([](auto expression) { return scalar_text(expression); }, concrete.expression());
            else if constexpr (runir::kr::features::IsConcreteFeatureOf<runir::kr::features::RelationalTag, Record>::value)
                return with_bound_inputs(feature.context(), [&] { return fmt::format("{}", concrete.query()); });
            else
                throw std::logic_error("An anonymous Datalog feature: a Datalog feature is named after its head.");
        },
        feature.variant());
}

}  // namespace

template<runir::kr::features::FeatureTag FeatureTag, typename C>
fmt::format_context::iterator
fmt::formatter<urd::index_view<runir::kr::features::Feature<FeatureTag>, C>>::format(const urd::index_view<runir::kr::features::Feature<FeatureTag>, C>& value,
                                                                            fmt::format_context& context) const
{
    auto out = fmt::format_to(context.out(), "(:{}", FeatureTag::keyword);
    {
        const auto deeper = urd::scoped_indent();
        out = fmt::format_to(out, "{}(:symbol {})", urd::new_line(), value.symbol());
        out = std::visit([&](auto concrete) { return fmt::format_to(out, "{}{}", urd::new_line(), concrete); }, value.variant());
    }
    return fmt::format_to(out, "{})", urd::new_line());
}

template<runir::kr::features::FeatureTag FeatureTag, typename C>
fmt::format_context::iterator
fmt::formatter<urd::index_view<runir::kr::description_logic::adaptors::ConcreteFeature<FeatureTag>, C>>::format(const urd::index_view<runir::kr::description_logic::adaptors::ConcreteFeature<FeatureTag>, C>& value,
                                                                                    fmt::format_context& context) const
{
    return fmt::format_to(context.out(),
                          "(:expression {})",
                          with_bound_inputs(value.context(),
                                            [&] { return std::visit([](auto expression) { return fmt::format("{}", expression); }, value.feature()); }));
}

template<runir::kr::features::FeatureTag Category, typename C>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::indexicals::adaptors::ConcreteFeature<Category>, C>>::format(
    const urd::index_view<runir::kr::indexicals::adaptors::ConcreteFeature<Category>, C>& value,
    fmt::format_context& context) const
{ return fmt::format_to(context.out(), "(:expression ({}))", runir::kr::indexicals::adaptors::text(value)); }

template<runir::kr::features::FeatureTag Category, typename C>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::datalog::adaptors::ConcreteFeature<Category>, C>>::format(
    const urd::index_view<runir::kr::datalog::adaptors::ConcreteFeature<Category>, C>& value,
    fmt::format_context& context) const
{ return fmt::format_to(context.out(), "(:head {})", std::string_view(value.relation().name())); }

template<runir::kr::measures::adaptors::MeasureCategory Category, typename C>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::measures::adaptors::ConcreteFeature<Category>, C>>::format(
    const urd::index_view<runir::kr::measures::adaptors::ConcreteFeature<Category>, C>& value,
    fmt::format_context& context) const
{ return fmt::format_to(context.out(), "(:expression {})", measure_text(value)); }

template<runir::kr::relational::adaptors::QueryCategory Category, typename C>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::relational::adaptors::ConcreteFeature<Category>, C>>::format(
    const urd::index_view<runir::kr::relational::adaptors::ConcreteFeature<Category>, C>& value,
    fmt::format_context& context) const
{ return fmt::format_to(context.out(), "(:expression {})", with_bound_inputs(value.context(), [&] { return fmt::format("{}", value.query()); })); }

template<runir::kr::propositional::adaptors::PropositionalCategory Category, typename C>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::propositional::adaptors::ConcreteFeature<Category>, C>>::format(
    const urd::index_view<runir::kr::propositional::adaptors::ConcreteFeature<Category>, C>& value,
    fmt::format_context& context) const
{ return fmt::format_to(context.out(), "(:expression {})", std::visit([](auto expression) { return scalar_text(expression); }, value.expression())); }

template<runir::kr::arithmetic::adaptors::ArithmeticCategory Category, typename C>
fmt::format_context::iterator fmt::formatter<urd::index_view<runir::kr::arithmetic::adaptors::ConcreteFeature<Category>, C>>::format(
    const urd::index_view<runir::kr::arithmetic::adaptors::ConcreteFeature<Category>, C>& value,
    fmt::format_context& context) const
{ return fmt::format_to(context.out(), "(:expression {})", std::visit([](auto expression) { return scalar_text(expression); }, value.expression())); }

// The features over the features repository.
template struct fmt::formatter<urd::index_view<runir::kr::features::Feature<runir::kr::features::RelationTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::features::Feature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::description_logic::adaptors::ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::indexicals::adaptors::ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::indexicals::adaptors::ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::indexicals::adaptors::ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::datalog::adaptors::ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::datalog::adaptors::ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::datalog::adaptors::ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::measures::adaptors::ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::measures::adaptors::ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::relational::adaptors::ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::relational::adaptors::ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::arithmetic::adaptors::ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::arithmetic::adaptors::ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>>;
template struct fmt::formatter<urd::index_view<runir::kr::propositional::adaptors::ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>>;

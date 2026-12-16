// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/policy/syntax/formatter.hpp"

#include "runir/kr/indexicals/syntax/argument_view.hpp"
#include "runir/kr/indexicals/syntax/register_view.hpp"
#include "runir/kr/description_logic/semantics/formatter.hpp"
#include "runir/kr/policy/syntax/condition_view.hpp"
#include "runir/kr/policy/syntax/effect_view.hpp"
#include "runir/kr/description_logic/adaptors/syntax/feature_view.hpp"
#include "runir/kr/datalog/adaptors/syntax/program_view.hpp"
#include "runir/kr/measures/adaptors/syntax/feature_view.hpp"
#include "runir/kr/relational/adaptors/syntax/feature_view.hpp"
#include "runir/kr/indexicals/adaptors/syntax/feature_view.hpp"
#include "runir/kr/policy/semantics/execution_view.hpp"
#include "runir/kr/policy/syntax/module_view.hpp"
#include "runir/kr/policy/syntax/order_term_view.hpp"
#include "runir/kr/policy/semantics/program_executor_data.hpp"
#include "runir/kr/policy/syntax/program_view.hpp"
#include "runir/kr/policy/syntax/repository.hpp"
#include "runir/kr/policy/syntax/reset_pair_view.hpp"
#include "runir/kr/policy/syntax/rule_view.hpp"
#include "runir/kr/policy/syntax/xcondition_view.hpp"
#include "runir/kr/policy/syntax/xeffect_view.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/policy/syntax/memory_state_view.hpp"
#include "runir/kr/policy/syntax/module_symbol_view.hpp"
#include "runir/kr/policy/semantics/proof_status.hpp"
#include "runir/kr/policy/syntax/rule_variant_view.hpp"

#include <concepts>
#include <fmt/format.h>
#include <fmt/ranges.h>
#include <urd/format.hpp>
#include <variant>
#include <yggdrasil/formatting/cista_formatters.hpp>

// A section of symbols is written on one line, (:name s1 s2 ...), so that an empty one stays closed: (:effects). A
// feature, a rule argument or an order term names its feature by its symbol.

namespace rk = runir::kr;
namespace rp = runir::kr::policy;
namespace re = runir::kr::policy;

fmt::format_context::iterator fmt::formatter<re::OrderDirection>::format(re::OrderDirection value, fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", to_string(value)); }

using ArgumentNames = re::ArgumentNames<re::RuleView<re::CruleTag>>;

fmt::format_context::iterator fmt::formatter<re::ConditionOperation>::format(re::ConditionOperation value, fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", re::to_string(value)); }

fmt::format_context::iterator fmt::formatter<re::EffectOperation>::format(re::EffectOperation value, fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", re::to_string(value)); }

fmt::format_context::iterator fmt::formatter<re::ArgumentPosition>::format(re::ArgumentPosition value, fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", value.value); }

fmt::format_context::iterator fmt::formatter<re::ResetPairView>::format(const re::ResetPairView& value, fmt::format_context& context) const
{
    const auto symbol = [](auto feature) { return feature.symbol(); };
    return fmt::format_to(context.out(), "(:prec {} {})", symbol(value.before()), symbol(value.after()));
}

template<typename X>
fmt::format_context::iterator
fmt::formatter<std::pair<urd::index_view<X, re::Repository>, ArgumentNames>>::format(const std::pair<urd::index_view<X, re::Repository>, ArgumentNames>& value,
                                                                                     fmt::format_context& context) const
{
    const auto& [predicate, names] = value;
    const auto& rule = names.rule;
    auto out = fmt::format_to(context.out(), "({}", predicate.operation());
    std::visit(
        [&]<typename Reference>(const Reference& reference)
        {
            if constexpr (std::same_as<Reference, re::ArgumentPosition>)
            {
                const auto position = reference.value;
                if (rule && position < rule->argument_names().size())
                    out = fmt::format_to(out, " (:argument {})", rule->argument_names().at(position));
                else
                    out = fmt::format_to(out, " (:argument arg{})", position);
            }
            else
                out = fmt::format_to(out, " (:register (:concept {}))", reference.name());
        },
        predicate.object());
    return fmt::format_to(out, " (:relation {}))", predicate.feature().symbol());
}

fmt::format_context::iterator fmt::formatter<re::XConditionView>::format(const re::XConditionView& value, fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", std::pair { value, ArgumentNames {} }); }

fmt::format_context::iterator fmt::formatter<re::XEffectView>::format(const re::XEffectView& value, fmt::format_context& context) const
{ return fmt::format_to(context.out(), "{}", std::pair { value, ArgumentNames {} }); }

template<re::RuleKind Kind>
fmt::format_context::iterator fmt::formatter<re::RuleView<Kind>>::format(const re::RuleView<Kind>& value, fmt::format_context& context) const
{
    const auto symbol = [](auto feature) { return feature.symbol(); };

    auto out = fmt::format_to(context.out(), "(:{}", Kind::keyword);
    {
        const auto deeper = urd::scoped_indent();
        const auto write_conditions = [&]
        {
            out = fmt::format_to(out, "{}(:conditions", urd::new_line());
            for (const auto& condition : value.conditions())
                out = std::visit([&](auto concrete) { return fmt::format_to(out, " {}", concrete); }, condition);
            out = fmt::format_to(out, ")");
        };
        // A concept rule names its action and arguments first, as it is written (docs/concept-policies.rst).
        if constexpr (std::same_as<Kind, re::CruleTag>)
        {
            out = fmt::format_to(out, "{}(:action {:?})", urd::new_line(), value.action_name().view());
            out = fmt::format_to(out, "{}(:arguments", urd::new_line());
            for (const auto& name : value.argument_names())
                out = fmt::format_to(out, " {}", name);
            out = fmt::format_to(out, ")");
        }
        write_conditions();

        const auto write_effects = [&](auto rule)
        {
            out = fmt::format_to(out, "{}(:effects", urd::new_line());
            for (const auto& effect : rule.effects())
                out = std::visit([&](auto concrete) { return fmt::format_to(out, " {}", concrete); }, effect);
            out = fmt::format_to(out, ")");
        };

        if constexpr (re::BindingRuleKind<Kind>)
        {
            using Category = re::RuleCategoryFor<Kind>;
            out = fmt::format_to(out, "{}(:relation {})", urd::new_line(), symbol(value.feature()));
            out = fmt::format_to(out, "{}(:register", urd::new_line());
            {
                const auto slot = urd::scoped_indent();
                out = fmt::format_to(out, "{}(:{} {})", urd::new_line(), Category::keyword, value.slot().name());
            }
            out = fmt::format_to(out, "{})", urd::new_line());
            if (!value.effects().empty())
                write_effects(value);
            if constexpr (std::same_as<Kind, re::ChooseTag<Category>>)
            {
                if (!value.order().empty())
                {
                    out = fmt::format_to(out, "{}(:order", urd::new_line());
                    for (auto term : value.order())
                        out = fmt::format_to(out, " ({} {})", term.direction(), std::visit(symbol, term.feature()));
                    out = fmt::format_to(out, ")");
                }
            }
        }
        else if constexpr (std::same_as<Kind, re::PolicyTag>)
        {
            write_effects(value);
        }
        else if constexpr (std::same_as<Kind, re::DoTag>)
        {
            out = fmt::format_to(out, "{}(:action {:?})", urd::new_line(), value.action_name().view());
            out = fmt::format_to(out, "{}(:arguments", urd::new_line());
            for (auto argument : value.arguments())
                out = fmt::format_to(out, " {}", symbol(argument));
            out = fmt::format_to(out, ")");
            write_effects(value);
        }
        else if constexpr (std::same_as<Kind, re::ActionTag>)
        {
            out = fmt::format_to(out, "{}(:action {:?})", urd::new_line(), value.action_name().view());
            out = fmt::format_to(out, "{}(:relation {})", urd::new_line(), symbol(value.feature()));
            write_effects(value);
        }
        else if constexpr (std::same_as<Kind, re::CruleTag>)
        {
            out = fmt::format_to(out, "{}(:xconditions", urd::new_line());
            for (auto predicate : value.xconditions())
                out = fmt::format_to(out, " {}", std::pair { predicate, ArgumentNames { value } });
            out = fmt::format_to(out, ")");
            out = fmt::format_to(out, "{}(:xeffects", urd::new_line());
            for (auto predicate : value.xeffects())
                out = fmt::format_to(out, " {}", std::pair { predicate, ArgumentNames { value } });
            out = fmt::format_to(out, ")");
            write_effects(value);
        }
        else if constexpr (std::same_as<Kind, re::CallTag>)
        {
            out = fmt::format_to(out, "{}(:callee {})", urd::new_line(), value.callee().name());
            out = fmt::format_to(out, "{}(:arguments", urd::new_line());
            for (const auto& argument : value.arguments())
                out = fmt::format_to(out, " {}", std::visit(symbol, argument));
            out = fmt::format_to(out, ")");
            write_effects(value);
        }
    }
    return fmt::format_to(out, "{})", urd::new_line());
}

fmt::format_context::iterator fmt::formatter<re::RuleVariantView>::format(const re::RuleVariantView& value, fmt::format_context& context) const
{
    return std::visit([&](auto concrete) { return fmt::format_to(context.out(), "{}", concrete); }, value.variant());
}

fmt::format_context::iterator fmt::formatter<re::ModuleView>::format(const re::ModuleView& value, fmt::format_context& context) const
{
    auto out = fmt::format_to(context.out(), "(:module");
    {
        const auto deeper = urd::scoped_indent();
        out = fmt::format_to(out, "{}(:symbol {})", urd::new_line(), value.symbol().name());

        const auto write_declarations = [&]<typename Category>(Category, auto declarations)
        {
            for (auto declaration : declarations)
                out = fmt::format_to(out, " (:{} {})", Category::keyword, declaration.name());
        };
        out = fmt::format_to(out, "{}(:arguments", urd::new_line());
        write_declarations(rk::description_logic::ConceptTag {}, value.arguments<rk::description_logic::ConceptTag>());
        write_declarations(rk::description_logic::RoleTag {}, value.arguments<rk::description_logic::RoleTag>());
        write_declarations(rk::description_logic::BooleanTag {}, value.arguments<rk::description_logic::BooleanTag>());
        write_declarations(rk::description_logic::NumericalTag {}, value.arguments<rk::description_logic::NumericalTag>());
        out = fmt::format_to(out, ")");
        out = fmt::format_to(out, "{}(:registers", urd::new_line());
        write_declarations(rk::description_logic::ConceptTag {}, value.registers<rk::description_logic::ConceptTag>());
        write_declarations(rk::description_logic::RoleTag {}, value.registers<rk::description_logic::RoleTag>());
        out = fmt::format_to(out, ")");

        out = fmt::format_to(out, "{}(:entry {})", urd::new_line(), value.entry_memory_state().name());
        out = fmt::format_to(out, "{}(:memory", urd::new_line());
        for (auto state : value.memory_states())
            out = fmt::format_to(out, " {}", state.name());
        out = fmt::format_to(out, ")");

        // The :datalog section as written, so that the module parses again.
        if (!value.datalog().empty())
            out = fmt::format_to(out, "{}(:datalog {})", urd::new_line(), value.datalog());

        out = fmt::format_to(out, "{}(:features", urd::new_line());
        {
            const auto features = urd::scoped_indent();
            const auto write_features = [&](auto range)
            {
                for (auto feature : range)
                    out = fmt::format_to(out, "{}{}", urd::new_line(), feature);
            };
            write_features(value.features<rk::features::RelationTag>());
            write_features(value.features<rk::description_logic::BooleanTag>());
            write_features(value.features<rk::description_logic::NumericalTag>());
        }
        out = fmt::format_to(out, "{})", urd::new_line());

        out = fmt::format_to(out, "{}(:rules", urd::new_line());
        {
            const auto rules = urd::scoped_indent();
            for (const auto& transition : value.memory_transitions())
            {
                if (transition.empty())
                    continue;
                const auto first = transition.front();
                out = fmt::format_to(out, "{}(:rule", urd::new_line());
                {
                    const auto rule_sections = urd::scoped_indent();
                    out = fmt::format_to(out, "{}(:symbol {})", urd::new_line(), first.symbol());
                    out = fmt::format_to(out, "{}(:expression", urd::new_line());
                    {
                        const auto expression = urd::scoped_indent();
                        std::visit(
                            [&](auto first_rule)
                            {
                                out = fmt::format_to(out, "{}(:source-memory {})", urd::new_line(), first_rule.source().name());
                                if constexpr (rp::transition_rule<decltype(first_rule)>)
                                    out = fmt::format_to(out, "{}(:target-memory {})", urd::new_line(), first_rule.target().name());
                            },
                            first.variant());
                        for (auto rule : transition)
                            out = fmt::format_to(out, "{}{}", urd::new_line(), rule);
                    }
                    out = fmt::format_to(out, "{})", urd::new_line());
                }
                out = fmt::format_to(out, "{})", urd::new_line());
            }
        }
        out = fmt::format_to(out, "{})", urd::new_line());

        // An indexical module's :reset-spo section, empty or not.
        if (value.indexical())
        {
            out = fmt::format_to(out, "{}(:reset-spo", urd::new_line());
            for (const auto pair : value.reset_pairs())
                out = fmt::format_to(out, " {}", pair);
            out = fmt::format_to(out, ")");
        }
    }
    return fmt::format_to(out, "{})", urd::new_line());
}

fmt::format_context::iterator fmt::formatter<re::ProgramView>::format(const re::ProgramView& value, fmt::format_context& context) const
{
    auto out = fmt::format_to(context.out(), "(:program");
    {
        const auto deeper = urd::scoped_indent();
        out = fmt::format_to(out, "{}(:entry {})", urd::new_line(), value.entry_mod().symbol().name());
        for (auto module_ : value.modules())
            out = fmt::format_to(out, "{}{}", urd::new_line(), module_);
    }
    return fmt::format_to(out, "{})", urd::new_line());
}

template<tyr::TaskKind Kind>
fmt::format_context::iterator fmt::formatter<urd::data<rp::ProgramProofVertexLabel<Kind>>>::format(
    const urd::data<rp::ProgramProofVertexLabel<Kind>>& value,
    fmt::format_context& context) const
{
    const auto state = value.program_state;
    return fmt::format_to(context.out(),
                          "state={} module={} initial={} goal={} alive={} unsolvable={}",
                          state.state().index(),
                          state.module_state().mod().symbol().name(),
                          value.is_initial,
                          value.is_goal,
                          value.is_alive,
                          value.is_unsolvable);
}

template<tyr::TaskKind Kind>
fmt::format_context::iterator fmt::formatter<re::ProgramProofResults<Kind>>::format(const re::ProgramProofResults<Kind>& value,
                                                                                    fmt::format_context& context) const
{
    return fmt::format_to(context.out(),
                          "ProgramProofResults(status={}, graph_vertices={}, graph_edges={}, deadend_states={}, open_states={}, "
                          "num_expanded={}, num_generated={}, num_backtracks={}, choice_depth={}, choice_width={})",
                          rp::to_string(value.status),
                          value.graph ? value.graph->num_vertices() : 0,
                          value.graph ? value.graph->num_edges() : 0,
                          value.deadend_states.size(),
                          value.open_states.size(),
                          value.statistics.num_expanded,
                          value.statistics.num_generated,
                          value.statistics.num_backtracks,
                          value.statistics.choice_depth,
                          value.statistics.choice_width);
}

template struct fmt::formatter<re::RuleView<re::LoadTag<rk::description_logic::ConceptTag>>>;
template struct fmt::formatter<re::RuleView<re::LoadTag<rk::description_logic::RoleTag>>>;
template struct fmt::formatter<re::RuleView<re::ChooseTag<rk::description_logic::ConceptTag>>>;
template struct fmt::formatter<re::RuleView<re::ChooseTag<rk::description_logic::RoleTag>>>;
template struct fmt::formatter<re::RuleView<re::PolicyTag>>;
template struct fmt::formatter<re::RuleView<re::ControlTag>>;
template struct fmt::formatter<re::RuleView<re::DoTag>>;
template struct fmt::formatter<re::RuleView<re::CallTag>>;
template struct fmt::formatter<re::RuleView<re::ActionTag>>;
template struct fmt::formatter<re::RuleView<re::BacktrackTag>>;
template struct fmt::formatter<re::RuleView<re::CruleTag>>;
template struct fmt::formatter<std::pair<re::XConditionView, ArgumentNames>>;
template struct fmt::formatter<std::pair<re::XEffectView, ArgumentNames>>;
template struct fmt::formatter<urd::data<rp::ProgramProofVertexLabel<tyr::GroundTag>>>;
template struct fmt::formatter<urd::data<rp::ProgramProofVertexLabel<tyr::LiftedTag>>>;
template struct fmt::formatter<re::ProgramProofResults<tyr::GroundTag>>;
template struct fmt::formatter<re::ProgramProofResults<tyr::LiftedTag>>;

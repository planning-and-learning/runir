// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "kr/datalog/outputs/syntax/ast_builder.hpp"

#include "kr/relational/outputs/syntax/ast_builder.hpp"
#include "runir/kr/features/syntax/arity.hpp"
#include "kr/features/syntax/ast_builder.hpp"
#include "kr/features/syntax/resolution.hpp"
#include "runir/kr/errors.hpp"
#include "runir/kr/policy/syntax/repository.hpp"
#include "runir/kr/relational/outputs/syntax/feature_view.hpp"

#include <algorithm>
#include <boost/variant/apply_visitor.hpp>
#include <charconv>
#include <concepts>
#include <memory>
#include <runir/kr/datalog/syntax/construction.hpp>
#include <runir/kr/datalog/semantics/incremental/evaluator.hpp>
#include <stdexcept>
#include <string_view>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::kr::datalog::outputs
{

namespace description_logic = runir::kr::description_logic;
namespace expression = runir::kr::relational::expression;
namespace ydl = runir::kr::datalog;

namespace
{

namespace xast = runir::kr::policy::ast;
namespace relational = runir::kr::relational::outputs;

class ProgramTranslator
{
public:
    ProgramTranslator(tyr::formalism::DomainView domain,
                      const runir::kr::features::Names& names,
                      runir::kr::features::Repository& repository,
                      runir::kr::features::LanguageBuilders& builders,
                      const urd::Store<urd::map<std::string, size_t>, urd::sorted>& arities,
                      const urd::Store<urd::set<std::string>, urd::sorted>& weighted,
                      const ygg::diagnostics::DiagnosticContext& diagnostics) :
        m_domain(domain),
        m_names(&names),
        m_repository(&repository),
        m_builders(&builders),
        m_diagnostics(&diagnostics)
    {
        for (const auto& [name, arity] : arities)
        {
            auto data = std::make_unique<urd::data<ydl::RelationSymbol>>();
            data->id = m_derived.size();
            data->arity = arity;
            data->name = name;
            data->weighted = weighted.contains(name);
            m_derived.emplace(name, datalog().insert(*data).first.index());
        }
    }

    void add_rule(const xast::DatalogRule& syntax)
    {
        m_variables.clear();
        auto rule = std::make_unique<urd::data<ydl::Rule>>();
        auto head_terms = syntax.head.terms;
        if (syntax.head.min)
            head_terms.push_back(*syntax.head.min);
        rule->head = atom(syntax.head.relation, head_terms, head_relation(syntax.head.relation)).index();
        for (const auto& literal : syntax.body)
            boost::apply_visitor(
                [&]<typename T>(const T& node)
                {
                    if constexpr (std::same_as<T, xast::DatalogAggregate>)
                        aggregate(node, rule->aggregates);
                    else
                        condition(node, rule->atoms, rule->negated, rule->comparisons, rule->arithmetic);
                },
                literal);
        try
        {
            m_rules.push_back(datalog().insert(*rule).first.index());
        }
        catch (const std::invalid_argument& error)
        {
            (*m_diagnostics).throw_at(syntax, InvalidExpressionError(std::string("Datalog rule: ") + error.what()));
        }
    }

    /// Per head that a feature reads, a program with that head as its one output, so that reading a head evaluates only
    /// what it depends on; each input slot reads a relational feature over its query, an empty query where the program
    /// does not read it.
    urd::Store<urd::map<std::string, urd::index<runir::kr::datalog::outputs::Program>>, urd::sorted> finish(const runir::kr::features::ast::Identifier& reference,
                                                                                          const urd::Store<urd::set<std::string>, urd::sorted>& read_heads)
    {
        auto program = std::make_unique<urd::data<ydl::Program>>();
        for (const auto rule : m_rules)
            program->rules.push_back(rule);
        const auto view = datalog().insert(*program).first;
        // The evaluators below only plan the program; they read no relations.
        auto scratch = ygg::FreeScratchRelations();
        try
        {
            // Validates the stratification.
            auto heads = urd::Store<urd::sequence<ydl::RelationSymbolView>>();
            for (const auto& [name, relation] : m_derived)
                heads.push_back(datalog().view(relation));
            [[maybe_unused]] const auto evaluator = ydl::incremental::Evaluator(scratch, view, heads);
        }
        catch (const std::invalid_argument& error)
        {
            (*m_diagnostics).throw_at(reference, InvalidExpressionError(std::string("Datalog program: ") + error.what()));
        }
        auto& repository = *m_repository;
        auto& builder = m_builders->features;
        auto programs = urd::Store<urd::map<std::string, urd::index<runir::kr::datalog::outputs::Program>>, urd::sorted>();
        for (const auto& [name, relation] : m_derived)
        {
            if (!read_heads.contains(name))
                continue;
            const auto output = datalog().view(relation);
            const auto evaluator = ydl::incremental::Evaluator(scratch, view, std::span(&output, 1));
            auto data = runir::kr::policy::checkout<runir::kr::datalog::outputs::Program>(builder);
            data->program = view.index().value;
            for (size_t slot = 0; slot < m_inputs.size(); ++slot)
            {
                auto input = m_inputs[slot];
                if (!evaluator.reads(slot))
                {
                    auto empty = ygg::formalism::checkout<expression::Query<expression::QueryEmptyTag>>(m_builders->relational);
                    empty->columns = columns(expression::schema_of(expressions().view(input)).size());
                    input = query(*empty);
                }
                if (expressions().view(input).is_static())
                    data->static_slots.push_back(slot);
                auto bound = std::make_unique<urd::data<runir::kr::datalog::inputs::Input>>();
                bound->feature = runir::kr::features::InputIdentifier<runir::kr::features::RelationTag>(
                    relational::intern_feature(expressions().view(input), "", repository, builder).index().value);
                data->inputs.push_back(datalog().insert(*bound).first.index().value);
            }
            data->outputs.push_back(relation.value);
            programs.emplace(name, repository.insert(*data, builder).first.index());
        }
        return programs;
    }

    [[nodiscard]] urd::index<ydl::RelationSymbol> derived(const std::string& name) const { return m_derived.at(name); }

private:
    tyr::formalism::DomainView m_domain;
    const runir::kr::features::Names* m_names;
    runir::kr::features::Repository* m_repository;
    runir::kr::features::LanguageBuilders* m_builders;
    const ygg::diagnostics::DiagnosticContext* m_diagnostics;
    urd::Store<urd::map<std::string, urd::index<ydl::RelationSymbol>>, urd::sorted> m_derived;
    urd::Store<urd::sequence<urd::index<expression::Query<>>>> m_inputs;
    urd::Store<urd::map<ygg::uint_t, urd::index<ydl::RelationSymbol>>, urd::sorted> m_input_relations;  ///< By input query index.
    urd::Store<urd::map<std::string, ygg::uint_t>, urd::sorted> m_variables;
    urd::Store<urd::sequence<urd::index<ydl::Rule>>> m_rules;

    ydl::Repository& datalog() { return m_repository->get<runir::kr::datalog::Repository>(); }

    expression::Repository& expressions() const { return m_repository->get<expression::Repository>(); }


    /// A variable, a number (digits), or an object constant.
    ydl::Term term(const runir::kr::features::ast::Identifier& name)
    {
        if (name.text.starts_with('?'))
            return ydl::Term::variable(m_variables.try_emplace(name.text, ygg::to_uint_t(m_variables.size())).first->second);
        if (std::ranges::all_of(name.text, [](char c) { return c >= '0' && c <= '9'; }))
        {
            const auto text = std::string_view(name.text);
            auto value = ygg::uint_t { 0 };
            const auto [end, error] = std::from_chars(text.begin(), text.end(), value);
            if (error != std::errc() || end != text.end() || value == ydl::Arithmetic::infinity)
                (*m_diagnostics).throw_at(name, InvalidExpressionError("The number " + name.text + " is too large."));
            return ydl::Term::constant(value);
        }
        return ydl::Term::constant(runir::kr::features::require_object(m_domain, name, (*m_diagnostics)).index().value);
    }

    ydl::AtomView atom(const runir::kr::features::ast::Identifier& name, const urd::Store<urd::sequence<runir::kr::features::ast::Identifier>>& terms, urd::index<ydl::RelationSymbol> relation)
    {
        auto data = std::make_unique<urd::data<ydl::Atom>>();
        data->relation = relation;
        for (const auto& t : terms)
            data->terms.push_back(term(t));
        try
        {
            return datalog().insert(*data).first;
        }
        catch (const std::invalid_argument&)
        {
            (*m_diagnostics).throw_at(name, ArityMismatchError(name.text, datalog().view(relation).arity(), terms.size()));
        }
    }

    urd::index<ydl::RelationSymbol> head_relation(const runir::kr::features::ast::Identifier& name)
    {
        const auto it = m_derived.find(name.text);
        if (it == m_derived.end())
            (*m_diagnostics).throw_at(name, InvalidExpressionError("Not a Datalog head: " + name.text));
        return it->second;
    }

    /// The columns _0, ..., _{arity - 1} of an input query, read positionally.
    [[nodiscard]] urd::Store<urd::sequence<urd::child<expression::QueryColumn, expression::Repository>>> columns(size_t arity) const
    {
        auto names = urd::Store<urd::sequence<runir::kr::features::ast::Identifier>>(arity);
        for (size_t i = 0; i < arity; ++i)
            names[i].text = "_" + std::to_string(i);
        return relational::build_columns(names, expressions(), m_builders->relational);
    }

    template<typename Tag>
    [[nodiscard]] urd::index<expression::Query<>> query(urd::builder<expression::Query<Tag>, expression::Repository>& data) const
    { return relational::intern_query(data, expressions(), m_builders->relational).index(); }

    /// The input relation of an input query, a new input slot for a new query.
    urd::index<ydl::RelationSymbol> input(urd::index<expression::Query<>> query, const std::string& name)
    {
        if (const auto it = m_input_relations.find(query.value); it != m_input_relations.end())
            return it->second;
        auto data = std::make_unique<urd::data<ydl::RelationSymbol>>();
        data->id = m_inputs.size();
        data->arity = expression::schema_of(expressions().view(query)).size();
        data->input = true;
        data->input_slot = m_inputs.size();
        data->name = name;
        const auto relation = datalog().insert(*data).first.index();
        m_inputs.push_back(query);
        m_input_relations.emplace(query.value, relation);
        return relation;
    }

    /// A predicate's atoms in the state, or in the goal's positive or negative literals.
    urd::index<ydl::RelationSymbol> predicate(const runir::kr::features::ast::Identifier& name, size_t arity, bool goal, bool polarity = true)
    {
        const auto make = [&]<typename T>(T, auto predicate) -> urd::index<expression::Query<>>
        {
            if (goal)
            {
                auto data = ygg::formalism::checkout<expression::Query<expression::AtomicGoalTag<T>>>(m_builders->relational);
                urd::assign(data->predicate, predicate);
                data->polarity = polarity;
                data->columns = columns(arity);
                return query(*data);
            }
            auto data = ygg::formalism::checkout<expression::Query<expression::AtomicStateTag<T>>>(m_builders->relational);
            urd::assign(data->predicate, predicate);
            data->columns = columns(arity);
            return query(*data);
        };
        const auto index = runir::kr::features::resolve_predicate(m_domain, name, arity, goal ? "goal atom" : "atom", (*m_diagnostics), make);
        return input(index, (goal ? (polarity ? "goal " : "goal not ") : "") + name.text);
    }

    /// A named feature, register or argument, as its feature.
    [[nodiscard]] std::optional<FeatureReference> named(const runir::kr::features::ast::Identifier& name) const
    {
        if (const auto it = m_names->features.find(name.text); it != m_names->features.end())
            return it->second;
        auto result = std::optional<FeatureReference> {};
        const auto find = [&](const auto& declarations)
        {
            for (const auto& declaration : declarations)
                if (!result && declaration.name == name.text)
                    result = declaration.feature;
        };
        find(m_names->registers);
        find(m_names->relation_arguments);
        find(m_names->boolean_arguments);
        find(m_names->numerical_arguments);
        return result;
    }

    /// The relation of a body atom: a head, a feature, a register or argument of the module, or a domain predicate.
    urd::index<ydl::RelationSymbol> body_relation(const runir::kr::features::ast::Identifier& name, size_t arity)
    {
        if (const auto it = m_derived.find(name.text); it != m_derived.end())
            return it->second;
        if (const auto feature = named(name))
        {
            auto& repository = *m_repository;
            // A feature that reads the program's heads cannot be read by its rules.
            const auto reads_heads = [&]<typename FeatureTag>(urd::index<runir::kr::features::Feature<FeatureTag>> feature)
            {
                return std::visit([]<typename Concrete>(Concrete)
                                  { return std::same_as<typename Concrete::value_type, runir::kr::datalog::outputs::ConcreteFeature<FeatureTag>>; },
                                  repository.view(feature).variant());
            };
            // An input bound to the feature: a relation in as many columns as its arity, a Boolean in none, a number
            // in one.
            const auto index = std::visit(
                [&]<runir::kr::features::FeatureTag Category>(urd::index<runir::kr::features::Feature<Category>> resolved) -> urd::index<expression::Query<>>
                {
                    if (reads_heads(resolved))
                        (*m_diagnostics).throw_at(
                            name,
                            InvalidExpressionError("A Datalog rule reads " + name.text + ", a feature that reads the program's heads; define it as a rule."));
                    std::size_t arity = 0;
                    if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
                        arity = runir::kr::features::arity(repository.view(resolved));
                    else if constexpr (std::same_as<Category, runir::kr::features::NumericalTag>)
                        arity = 1;
                    auto input = ygg::formalism::checkout<runir::kr::relational::inputs::Input<Category>>(m_builders->relational);
                    input->feature = runir::kr::features::InputIdentifier<Category>(resolved.value);
                    auto data = ygg::formalism::checkout<expression::Query<expression::InputTag<Category>>>(m_builders->relational);
                    data->input = expressions().insert(*input, m_builders->relational).first.index();
                    data->columns = columns(arity);
                    return query(*data);
                },
                *feature);
            return input(index, name.text);
        }
        return predicate(name, arity, false);
    }

    /// Adds a literal other than an aggregate: an atom, a goal atom, a negated atom or goal atom, a comparison or arithmetic.
    void condition(const xast::DatalogCondition& syntax,
                   urd::Store<urd::sequence<urd::index<ydl::Atom>>, urd::flat>& atoms,
                   urd::Store<urd::sequence<urd::index<ydl::Atom>>, urd::flat>& negated,
                   urd::Store<urd::sequence<ydl::Comparison>, urd::flat>& comparisons,
                   urd::Store<urd::sequence<ydl::Arithmetic>, urd::flat>& arithmetic)
    {
        boost::apply_visitor(
            [&]<typename T>(const T& node)
            {
                if constexpr (std::same_as<T, xast::DatalogNegation>)
                    negated.push_back(atom(node.atom.relation, node.atom.terms, body_relation(node.atom.relation, node.atom.terms.size())).index());
                else if constexpr (std::same_as<T, xast::DatalogNegatedGoal>)
                    negated.push_back(
                        atom(node.atom.predicate, node.atom.terms, predicate(node.atom.predicate, node.atom.terms.size(), true, !node.atom.negative)).index());
                else if constexpr (std::same_as<T, xast::DatalogGoalAtom>)
                    atoms.push_back(atom(node.predicate, node.terms, predicate(node.predicate, node.terms.size(), true, !node.negative)).index());
                else if constexpr (std::same_as<T, xast::DatalogComparison>)
                {
                    using Operator = xast::DatalogComparisonOperator;
                    using Kind = ydl::Comparison::Kind;
                    const auto lhs = term(node.lhs), rhs = term(node.rhs);
                    switch (node.op)
                    {
                        case Operator::EQUAL:
                            comparisons.push_back(ydl::Comparison { Kind::EQUAL, lhs, rhs });
                            break;
                        case Operator::NOT_EQUAL:
                            comparisons.push_back(ydl::Comparison { Kind::NOT_EQUAL, lhs, rhs });
                            break;
                        case Operator::LESS:
                            comparisons.push_back(ydl::Comparison { Kind::LESS, lhs, rhs });
                            break;
                        case Operator::LESS_EQUAL:
                            comparisons.push_back(ydl::Comparison { Kind::LESS_EQUAL, lhs, rhs });
                            break;
                        case Operator::GREATER:
                            comparisons.push_back(ydl::Comparison { Kind::LESS, rhs, lhs });
                            break;
                        case Operator::GREATER_EQUAL:
                            comparisons.push_back(ydl::Comparison { Kind::LESS_EQUAL, rhs, lhs });
                            break;
                    }
                }
                else if constexpr (std::same_as<T, xast::DatalogArithmetic>)
                {
                    using Operator = xast::DatalogArithmeticOperator;
                    using Operation = ydl::Arithmetic::Operation;
                    const auto operation = node.op == Operator::ADD      ? Operation::ADD :
                                           node.op == Operator::SUBTRACT ? Operation::SUBTRACT :
                                           node.op == Operator::MULTIPLY ? Operation::MULTIPLY :
                                           node.op == Operator::DIVIDE   ? Operation::DIVIDE :
                                           node.op == Operator::MIN      ? Operation::MIN :
                                                                           Operation::MAX;
                    const auto lhs = term(node.lhs), rhs = term(node.rhs);
                    arithmetic.push_back(ydl::Arithmetic { operation, lhs, rhs, term(node.result).value });
                }
                else
                    atoms.push_back(atom(node.relation, node.terms, body_relation(node.relation, node.terms.size())).index());
            },
            syntax);
    }

    /// (count ?n (condition...)), (sum ?n ?v (condition...)), (min ...), (max ...).
    void aggregate(const xast::DatalogAggregate& syntax, urd::Store<urd::sequence<urd::index<ydl::Aggregate>>, urd::flat>& aggregates)
    {
        using Function = xast::DatalogAggregateFunction;
        if ((syntax.function == Function::COUNT) == syntax.value.has_value())
            (*m_diagnostics).throw_at(syntax,
                                             InvalidExpressionError("Expected an aggregate: (count ?n (literal...)) or (sum|min|max ?n ?value (literal...))."));
        auto data = std::make_unique<urd::data<ydl::Aggregate>>();
        data->function = syntax.function == Function::COUNT ? ydl::AggregateFunction::COUNT :
                         syntax.function == Function::SUM   ? ydl::AggregateFunction::SUM :
                         syntax.function == Function::MIN   ? ydl::AggregateFunction::MIN :
                                                              ydl::AggregateFunction::MAX;
        data->result = term(syntax.result).value;
        if (syntax.value)
            data->value = term(*syntax.value).value;
        for (const auto& literal : syntax.body)
            condition(literal, data->atoms, data->negated, data->comparisons, data->arithmetic);
        try
        {
            aggregates.push_back(datalog().insert(*data).first.index());
        }
        catch (const std::invalid_argument& error)
        {
            (*m_diagnostics).throw_at(syntax, InvalidExpressionError(std::string("Datalog aggregate: ") + error.what()));
        }
    }
};

}  // namespace

DatalogSection::DatalogSection(const DatalogRules* rules,
                               urd::Store<urd::set<std::string>, urd::sorted> read_heads,
                               tyr::formalism::DomainView domain,
                               const ygg::diagnostics::DiagnosticContext& diagnostics) :
    m_rules(rules),
    m_read_heads(std::move(read_heads)),
    m_domain(domain),
    m_diagnostics(&diagnostics)
{
    if (!rules)
        return;
    // The heads, their arities and whether they keep least values, so that rules may use heads defined later.
    auto minimizing = urd::Store<urd::map<std::string, bool>, urd::sorted>();
    for (const auto& rule : *rules)
    {
        const auto& name = rule.head.relation;
        const auto clashes = [&]<typename T>(T)
        { return std::ranges::any_of(domain.predicates<T>(), [&](auto predicate) { return predicate.name() == name.text; }); };
        if (clashes(tyr::formalism::StaticTag {}) || clashes(tyr::formalism::FluentTag {}) || clashes(tyr::formalism::DerivedTag {}))
            diagnostics.throw_at(name, InvalidExpressionError("A Datalog head cannot be named like the predicate " + name.text + "."));
        const auto arity = rule.head.terms.size() + (rule.head.min ? 1 : 0);
        if (const auto [it, inserted] = m_arities.emplace(name.text, arity); !inserted && it->second != arity)
            diagnostics.throw_at(name, ArityMismatchError(name.text, it->second, arity));
        if (const auto [it, inserted] = minimizing.emplace(name.text, rule.head.min.has_value()); !inserted && it->second != rule.head.min.has_value())
            diagnostics.throw_at(name, InvalidExpressionError("Either every rule of " + name.text + " has (min ...) as last head term or none."));
    }
    for (const auto& [name, minimum] : minimizing)
        if (minimum)
            m_weighted.insert(name);
}

urd::Store<urd::set<std::string>, urd::sorted> DatalogSection::read_names() const
{
    auto result = urd::Store<urd::set<std::string>, urd::sorted>();
    if (!m_rules)
        return result;
    const auto add = [&](const runir::kr::features::ast::Identifier& name)
    {
        if (!m_arities.contains(name.text))
            result.insert(name.text);
    };
    const auto add_condition = [&](const runir::kr::policy::ast::DatalogCondition& condition)
    {
        boost::apply_visitor(
            [&]<typename T>(const T& node)
            {
                if constexpr (std::same_as<T, runir::kr::policy::ast::DatalogAtom>)
                    add(node.relation);
                else if constexpr (std::same_as<T, runir::kr::policy::ast::DatalogNegation>)
                    add(node.atom.relation);
            },
            condition);
    };
    for (const auto& rule : *m_rules)
        for (const auto& literal : rule.body)
            boost::apply_visitor(
                [&]<typename T>(const T& node)
                {
                    if constexpr (std::same_as<T, runir::kr::policy::ast::DatalogAggregate>)
                    {
                        for (const auto& condition : node.body)
                            add_condition(condition);
                    }
                    else
                        add_condition(node);
                },
                literal);
    return result;
}

void DatalogSection::build(const runir::kr::features::Names& names,
                           runir::kr::features::Repository& repository,
                           runir::kr::features::LanguageBuilders& builders,
                           const runir::kr::features::ast::Identifier& reference)
{
    if (!m_rules)
        return;
    auto translator = ProgramTranslator(m_domain, names, repository, builders, m_arities, m_weighted, *m_diagnostics);
    for (const auto& rule : *m_rules)
        translator.add_rule(rule);
    m_programs = translator.finish(reference, m_read_heads);
    for (const auto& [name, arity] : m_arities)
        m_heads.emplace(name, translator.derived(name));
}

std::optional<HeadReference> DatalogSection::head(const runir::kr::features::ast::Identifier& name) const
{
    if (!m_arities.contains(name.text))
        return std::nullopt;
    const auto program = m_programs.find(name.text);
    if (program == m_programs.end())
        throw std::logic_error("Head " + name.text + ": the head was not found among the heads that features read.");
    return HeadReference { program->second, m_heads.at(name.text) };
}

/// A feature that reads a head of the section, named `symbol`: a set of object tuples of the head's
/// arity, a Boolean over a nullary head, or a numerical over a unary one (its least value).
template<runir::kr::features::FeatureTag Category>
runir::kr::features::FeatureReference build_feature(const runir::kr::policy::ast::HeadFeature<Category>& feature,
                                                    const runir::kr::features::ast::Identifier& symbol,
                                                    const DatalogSection& section,
                                                         runir::kr::features::Repository& repository,
                                                         runir::kr::features::Builder& builder,
                                                         const ygg::diagnostics::DiagnosticContext& diagnostics)
{
    const auto head = section.head(feature.head);
    if (!head)
        diagnostics.throw_at(feature.head, runir::kr::UndefinedSymbolError("Datalog head", feature.head.text));
    const auto arity = repository.view(head->relation).arity();
    if constexpr (!std::same_as<Category, runir::kr::features::RelationTag>)
    {
        const auto expected = std::same_as<Category, runir::kr::features::BooleanTag> ? std::size_t { 0 } : std::size_t { 1 };
        if (arity != expected)
            diagnostics.throw_at(feature.head,
                                 runir::kr::InvalidExpressionError("Datalog head " + feature.head.text + ": a " + Category::keyword + " feature reads a head of arity "
                                                                   + std::to_string(expected) + ", not " + std::to_string(arity) + "."));
    }
    auto concrete = runir::kr::features::checkout<runir::kr::datalog::outputs::ConcreteFeature<Category>>(builder);
    urd::assign(concrete->program, repository.view(head->program));
    concrete->relation = head->relation.value;
    return runir::kr::features::intern_concrete_feature<Category>(repository.insert(*concrete, builder).first, symbol.text, repository, builder).index();
}

template runir::kr::features::FeatureReference build_feature(const runir::kr::policy::ast::HeadFeature<runir::kr::features::RelationTag>&,
                                                             const runir::kr::features::ast::Identifier&,
                                                             const DatalogSection&,
                                                             runir::kr::features::Repository&,
                                                             runir::kr::features::Builder&,
                                                             const ygg::diagnostics::DiagnosticContext&);
template runir::kr::features::FeatureReference build_feature(const runir::kr::policy::ast::HeadFeature<runir::kr::features::BooleanTag>&,
                                                             const runir::kr::features::ast::Identifier&,
                                                             const DatalogSection&,
                                                             runir::kr::features::Repository&,
                                                             runir::kr::features::Builder&,
                                                             const ygg::diagnostics::DiagnosticContext&);
template runir::kr::features::FeatureReference build_feature(const runir::kr::policy::ast::HeadFeature<runir::kr::features::NumericalTag>&,
                                                             const runir::kr::features::ast::Identifier&,
                                                             const DatalogSection&,
                                                             runir::kr::features::Repository&,
                                                             runir::kr::features::Builder&,
                                                             const ygg::diagnostics::DiagnosticContext&);

}  // namespace runir::kr::datalog::outputs

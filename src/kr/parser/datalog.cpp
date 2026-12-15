// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "kr/parser/datalog.hpp"

#include "kr/parser/ext_constructors.hpp"
#include "kr/parser/resolution.hpp"
#include "runir/kr/errors.hpp"

#include <algorithm>
#include <boost/variant/apply_visitor.hpp>
#include <charconv>
#include <concepts>
#include <memory>
#include <runir/kr/datalog/syntax/construction.hpp>
#include <runir/kr/datalog/semantics/evaluator.hpp>
#include <stdexcept>
#include <string_view>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/core/config.hpp>

namespace runir::kr::parser::datalog
{

namespace dl = runir::kr::dl;
namespace ydl = runir::kr::datalog;

void FeatureResolver::declare(const runir::kr::dl::grammar::ast::Identifier& name, std::function<FeatureReference()> parse)
{
    if (!m_entries.emplace(name.text, Entry { std::move(parse), std::nullopt, false }).second)
        m_diagnostics->throw_at(name, DuplicateDefinitionError("feature", name.text));
}

std::optional<FeatureReference> FeatureResolver::resolve(const runir::kr::dl::grammar::ast::Identifier& name)
{
    const auto it = m_entries.find(name.text);
    if (it == m_entries.end())
        return std::nullopt;
    auto& entry = it->second;
    if (entry.value)
        return entry.value;
    if (entry.in_progress)
    {
        auto cycle = std::string();
        for (auto i = std::ranges::find(m_stack, name.text); i != m_stack.end(); ++i)
            cycle += *i + " -> ";
        m_diagnostics->throw_at(name, InvalidExpressionError("Feature `" + name.text + "` depends on itself: " + cycle + name.text + "."));
    }
    entry.in_progress = true;
    m_stack.push_back(name.text);
    auto value = entry.parse();
    m_stack.pop_back();
    entry.in_progress = false;
    entry.value = value;
    return value;
}

namespace
{

namespace xast = runir::kr::policy::ast;
namespace constructors = runir::kr::parser::constructors;

class ProgramTranslator
{
public:
    ProgramTranslator(tyr::formalism::DomainView domain,
                   dl::ConstructorRepository& repository,
                   dl::Builder& builder,
                   FeatureResolver& features,
                   const ext_constructors::ModuleReferences& references,
                   const urd::Store<urd::map<std::string, size_t>, urd::sorted>& arities,
                   const urd::Store<urd::set<std::string>, urd::sorted>& weighted,
                   const ygg::diagnostics::DiagnosticContext& diagnostics) :
        m_domain(domain),
        m_context(repository, builder, diagnostics, &references),
        m_features(&features)
    {
        for (const auto& [name, arity] : arities)
        {
            auto data = std::make_unique<urd::data<ydl::Relation>>();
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
            m_context.diagnostics().throw_at(syntax, InvalidExpressionError(std::string("Datalog rule: ") + error.what()));
        }
    }

    /// Per head that a feature reads, a program with that head as its one output, so that reading a head evaluates only
    /// what it depends on; the inputs it does not read are empty queries.
    urd::Store<urd::map<std::string, urd::index<dl::DatalogProgram>>, urd::sorted> finish(const runir::kr::dl::grammar::ast::Identifier& reference,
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
            auto heads = urd::Store<urd::sequence<ydl::RelationView>>();
            for (const auto& [name, relation] : m_derived)
                heads.push_back(datalog().view(relation));
            [[maybe_unused]] const auto evaluator = ydl::Evaluator(scratch, view, heads);
        }
        catch (const std::invalid_argument& error)
        {
            m_context.diagnostics().throw_at(reference, InvalidExpressionError(std::string("Datalog program: ") + error.what()));
        }
        auto programs = urd::Store<urd::map<std::string, urd::index<dl::DatalogProgram>>, urd::sorted>();
        for (const auto& [name, relation] : m_derived)
        {
            if (!read_heads.contains(name))
                continue;
            const auto output = datalog().view(relation);
            const auto evaluator = ydl::Evaluator(scratch, view, std::span(&output, 1));
            auto data = urd::data<dl::DatalogProgram>();
            data.program = view.index().value;
            for (size_t slot = 0; slot < m_inputs.size(); ++slot)
            {
                if (evaluator.reads(slot))
                    data.inputs.push_back(m_inputs[slot]);
                else
                {
                    auto empty = constructors::checkout<dl::Query<dl::QueryEmptyTag>>(m_context);
                    empty->columns = columns(dl::schema_of(m_context.repository().view(m_inputs[slot])).size());
                    data.inputs.push_back(query(constructors::intern(m_context, *empty).index()));
                }
            }
            data.outputs.push_back(relation.value);
            programs.emplace(name, m_context.repository().insert(data).first.index());
        }
        return programs;
    }

    [[nodiscard]] urd::index<ydl::Relation> derived(const std::string& name) const { return m_derived.at(name); }

private:
    tyr::formalism::DomainView m_domain;
    ext_constructors::ConstructorContext m_context;
    FeatureResolver* m_features;
    urd::Store<urd::map<std::string, urd::index<ydl::Relation>>, urd::sorted> m_derived;
    urd::Store<urd::sequence<urd::index<dl::Query<>>>> m_inputs;
    urd::Store<urd::map<ygg::uint_t, urd::index<ydl::Relation>>, urd::sorted> m_input_relations;  ///< By input query index.
    urd::Store<urd::map<std::string, ygg::uint_t>, urd::sorted> m_variables;
    urd::Store<urd::sequence<urd::index<ydl::Rule>>> m_rules;

    ydl::ProgramRepository& datalog() { return m_context.repository().get_program_repository(); }

    /// A variable, a number (digits), or an object constant.
    ydl::Term term(const runir::kr::dl::grammar::ast::Identifier& name)
    {
        if (name.text.starts_with('?'))
            return ydl::Term::variable(m_variables.try_emplace(name.text, ygg::to_uint_t(m_variables.size())).first->second);
        if (std::ranges::all_of(name.text, [](char c) { return c >= '0' && c <= '9'; }))
        {
            const auto text = std::string_view(name.text);
            auto value = ygg::uint_t { 0 };
            const auto [end, error] = std::from_chars(text.begin(), text.end(), value);
            if (error != std::errc() || end != text.end() || value == ydl::Arithmetic::infinity)
                m_context.diagnostics().throw_at(name, InvalidExpressionError("The number " + name.text + " is too large."));
            return ydl::Term::constant(value);
        }
        return ydl::Term::constant(require_object(m_domain, name, m_context.diagnostics()).index().value);
    }

    ydl::AtomView atom(const runir::kr::dl::grammar::ast::Identifier& name, const urd::Store<urd::sequence<runir::kr::dl::grammar::ast::Identifier>>& terms, urd::index<ydl::Relation> relation)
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
            m_context.diagnostics().throw_at(name, ArityMismatchError(name.text, datalog().view(relation).arity(), terms.size()));
        }
    }

    urd::index<ydl::Relation> head_relation(const runir::kr::dl::grammar::ast::Identifier& name)
    {
        const auto it = m_derived.find(name.text);
        if (it == m_derived.end())
            m_context.diagnostics().throw_at(name, InvalidExpressionError("Not a Datalog head: " + name.text));
        return it->second;
    }

    /// The columns _0, ..., _{arity - 1} of an input query, read positionally.
    [[nodiscard]] urd::Store<urd::sequence<urd::child<dl::QueryColumn, dl::ConstructorRepository>>> columns(size_t arity) const
    {
        auto names = urd::Store<urd::sequence<runir::kr::dl::grammar::ast::Identifier>>(arity);
        for (size_t i = 0; i < arity; ++i)
            names[i].text = "_" + std::to_string(i);
        return constructors::parse_columns(names, m_context);
    }

    template<typename Tag>
    [[nodiscard]] urd::index<dl::Query<>> query(urd::index<dl::Query<Tag>> index) const
    { return constructors::intern_query(m_context, index).index(); }

    /// The input relation of an input query, a new input slot for a new query.
    urd::index<ydl::Relation> input(urd::index<dl::Query<>> query, const std::string& name)
    {
        if (const auto it = m_input_relations.find(query.value); it != m_input_relations.end())
            return it->second;
        auto data = std::make_unique<urd::data<ydl::Relation>>();
        data->id = m_inputs.size();
        data->arity = dl::schema_of(m_context.repository().view(query)).size();
        data->input = true;
        data->input_slot = m_inputs.size();
        data->name = name;
        const auto relation = datalog().insert(*data).first.index();
        m_inputs.push_back(query);
        m_input_relations.emplace(query.value, relation);
        return relation;
    }

    /// A predicate's atoms in the state, or in the goal's positive or negative literals.
    urd::index<ydl::Relation> predicate(const runir::kr::dl::grammar::ast::Identifier& name, size_t arity, bool goal, bool polarity = true)
    {
        const auto make = [&]<typename T>(T, auto predicate) -> urd::index<dl::Query<>>
        {
            if (goal)
            {
                auto data = constructors::checkout<dl::Query<dl::AtomicGoalTag<T>>>(m_context);
                constructors::take(data->predicate, predicate);
                data->polarity = polarity;
                data->columns = columns(arity);
                return query(constructors::intern(m_context, *data).index());
            }
            auto data = constructors::checkout<dl::Query<dl::AtomicStateTag<T>>>(m_context);
            constructors::take(data->predicate, predicate);
            data->columns = columns(arity);
            return query(constructors::intern(m_context, *data).index());
        };
        const auto index = runir::kr::parser::resolve_predicate(m_domain, name, arity, goal ? "goal atom" : "atom", m_context.diagnostics(), make);
        return input(index, (goal ? (polarity ? "goal " : "goal not ") : "") + name.text);
    }

    /// A concept or role register or argument of the module, as the constructor that reads it.
    [[nodiscard]] std::optional<FeatureReference> module_reference(const runir::kr::dl::grammar::ast::Identifier& name) const
    {
        const auto& references = *m_context.references();
        const auto find = [&](const auto& table) -> std::optional<std::decay_t<decltype(table.by_name.begin()->second)>>
        {
            const auto it = table.by_name.find(name.text);
            return it == table.by_name.end() ? std::nullopt : std::optional(it->second);
        };
        // The record of a register or argument constructor.
        const auto reading = [&]<typename Category, typename Record>(auto reference) -> FeatureReference
        {
            auto data = dl::checkout<Record>(m_context.builder());
            if constexpr (requires { data->slot; })
                constructors::take(data->slot, m_context.repository().view(reference));
            else
                constructors::take(data->argument, m_context.repository().view(reference));
            return constructors::intern_constructor<Category>(m_context, ext_constructors::intern(m_context, *data).index()).index();
        };
        if (const auto r = find(references.concept_registers))
            return reading.template operator()<dl::ConceptTag, dl::Concept<dl::SemanticFamily, dl::RegisterTag>>(*r);
        if (const auto r = find(references.role_registers))
            return reading.template operator()<dl::RoleTag, dl::Role<dl::SemanticFamily, dl::RegisterTag>>(*r);
        if (const auto r = find(references.concept_arguments))
            return reading.template operator()<dl::ConceptTag, dl::Concept<dl::SemanticFamily, dl::ArgumentTag<dl::ConceptTag>>>(*r);
        if (const auto r = find(references.role_arguments))
            return reading.template operator()<dl::RoleTag, dl::Role<dl::SemanticFamily, dl::ArgumentTag<dl::RoleTag>>>(*r);
        if (const auto r = find(references.boolean_arguments))
            return reading.template operator()<dl::BooleanTag, dl::Boolean<dl::SemanticFamily, dl::ArgumentTag<dl::BooleanTag>>>(*r);
        if (const auto r = find(references.numerical_arguments))
            return reading.template operator()<dl::NumericalTag, dl::Numerical<dl::SemanticFamily, dl::ArgumentTag<dl::NumericalTag>>>(*r);
        return std::nullopt;
    }

    /// The relation of a body atom: a head, a feature, a register or argument of the module, or a domain predicate.
    urd::index<ydl::Relation> body_relation(const runir::kr::dl::grammar::ast::Identifier& name, size_t arity)
    {
        if (const auto it = m_derived.find(name.text); it != m_derived.end())
            return it->second;
        auto feature = m_features->resolve(name);
        if (!feature)
            feature = module_reference(name);
        if (feature)
        {
            const auto index = std::visit(
                [&]<typename T>(urd::index<T> resolved) -> urd::index<dl::Query<>>
                {
                    if constexpr (std::same_as<T, dl::Constructor<dl::ConceptTag>>)
                    {
                        auto data = constructors::checkout<dl::Query<dl::QueryConceptTag>>(m_context);
                        constructors::take(data->operand, m_context.repository().view(resolved));
                        data->columns = columns(1);
                        return query(constructors::intern(m_context, *data).index());
                    }
                    else if constexpr (std::same_as<T, dl::Constructor<dl::RoleTag>>)
                    {
                        auto data = constructors::checkout<dl::Query<dl::QueryRoleTag>>(m_context);
                        constructors::take(data->operand, m_context.repository().view(resolved));
                        data->columns = columns(2);
                        return query(constructors::intern(m_context, *data).index());
                    }
                    else if constexpr (std::same_as<T, dl::Constructor<dl::BooleanTag>>)
                    {
                        auto data = constructors::checkout<dl::Query<dl::QueryBooleanTag>>(m_context);
                        constructors::take(data->operand, m_context.repository().view(resolved));
                        return query(constructors::intern(m_context, *data).index());
                    }
                    else if constexpr (std::same_as<T, dl::Constructor<dl::NumericalTag>>)
                    {
                        auto data = constructors::checkout<dl::Query<dl::QueryNumericalTag>>(m_context);
                        constructors::take(data->operand, m_context.repository().view(resolved));
                        data->columns = columns(1);
                        return query(constructors::intern(m_context, *data).index());
                    }
                    else
                        return resolved;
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
            m_context.diagnostics().throw_at(syntax,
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
            m_context.diagnostics().throw_at(syntax, InvalidExpressionError(std::string("Datalog aggregate: ") + error.what()));
        }
    }
};

}  // namespace

DatalogSection::DatalogSection(const DatalogRules* rules,
                               urd::Store<urd::set<std::string>, urd::sorted> read_heads,
                               tyr::formalism::DomainView domain,
                               runir::kr::dl::ConstructorRepository& repository,
                               runir::kr::dl::Builder& builder,
                               FeatureResolver& features,
                               const ext_constructors::ModuleReferences& references,
                               const ygg::diagnostics::DiagnosticContext& diagnostics) :
    m_rules(rules),
    m_read_heads(std::move(read_heads)),
    m_domain(domain),
    m_repository(&repository),
    m_builder(&builder),
    m_features(&features),
    m_references(&references),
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

void DatalogSection::build(const runir::kr::dl::grammar::ast::Identifier& reference)
{
    m_building = true;
    auto builder = ProgramTranslator(m_domain, *m_repository, *m_builder, *m_features, *m_references, m_arities, m_weighted, *m_diagnostics);
    for (const auto& rule : *m_rules)
        builder.add_rule(rule);
    m_programs = builder.finish(reference, m_read_heads);
    m_built = true;
    for (const auto& [name, arity] : m_arities)
        m_heads.emplace(name, builder.derived(name));
    m_building = false;
}

std::optional<HeadReference> DatalogSection::head(const runir::kr::dl::grammar::ast::Identifier& name)
{
    if (!m_arities.contains(name.text))
        return std::nullopt;
    if (m_building)
        m_diagnostics->throw_at(
            name,
            InvalidExpressionError("q_head " + name.text + ": a Datalog rule reads a feature that reads the program's heads; define that feature as a rule."));
    if (!m_built)
        build(name);
    const auto program = m_programs.find(name.text);
    if (program == m_programs.end())
        throw std::logic_error("q_head " + name.text + ": the head was not found among the heads that features read.");
    return HeadReference { program->second, m_heads.at(name.text) };
}

void DatalogSection::validate(const runir::kr::dl::grammar::ast::Identifier& reference)
{
    if (m_rules && !m_built)
        build(reference);
}

}  // namespace runir::kr::parser::datalog

// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "kr/parser/datalog.hpp"

#include "kr/parser/ext_constructors.hpp"
#include "kr/parser/resolution.hpp"
#include "runir/kr/errors.hpp"
#include "runir/kr/policy/syntax/repository.hpp"
#include "runir/kr/relational/adaptors/syntax/feature_view.hpp"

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

namespace description_logic = runir::kr::description_logic;
namespace expression = runir::kr::relational::expression;
namespace ydl = runir::kr::datalog;

void FeatureResolver::declare(const runir::kr::description_logic::grammar::ast::Identifier& name, std::function<FeatureReference()> parse)
{
    if (!m_entries.emplace(name.text, Entry { std::move(parse), std::nullopt, false }).second)
        m_diagnostics->throw_at(name, DuplicateDefinitionError("feature", name.text));
}

std::optional<FeatureReference> FeatureResolver::resolve(const runir::kr::description_logic::grammar::ast::Identifier& name)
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
                   description_logic::Repository& repository,
                   description_logic::Builder& builder,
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
    /// what it depends on; each input slot reads a relational feature over its query, an empty query where the program
    /// does not read it.
    urd::Store<urd::map<std::string, urd::index<runir::kr::datalog::adaptors::Program>>, urd::sorted> finish(const runir::kr::description_logic::grammar::ast::Identifier& reference,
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
        auto& repository = *m_context.references()->repository;
        auto& builder = *m_context.references()->builder;
        auto programs = urd::Store<urd::map<std::string, urd::index<runir::kr::datalog::adaptors::Program>>, urd::sorted>();
        for (const auto& [name, relation] : m_derived)
        {
            if (!read_heads.contains(name))
                continue;
            const auto output = datalog().view(relation);
            const auto evaluator = ydl::Evaluator(scratch, view, std::span(&output, 1));
            auto data = runir::kr::policy::checkout<runir::kr::datalog::adaptors::Program>(builder);
            data->program = view.index().value;
            for (size_t slot = 0; slot < m_inputs.size(); ++slot)
            {
                auto input = m_inputs[slot];
                if (!evaluator.reads(slot))
                {
                    auto empty = constructors::checkout<expression::Query<expression::QueryEmptyTag>>(queries());
                    empty->columns = columns(expression::schema_of(expressions().view(input)).size());
                    input = query(constructors::intern(queries(), *empty).index());
                }
                if (expressions().view(input).is_static())
                    data->static_slots.push_back(slot);
                urd::append(data->inputs,
                            ext_constructors::intern_relational_feature<runir::kr::features::RelationTag>(expressions().view(input), "", repository, builder));
            }
            data->outputs.push_back(relation.value);
            programs.emplace(name, repository.insert(*data, builder).first.index());
        }
        return programs;
    }

    [[nodiscard]] urd::index<ydl::Relation> derived(const std::string& name) const { return m_derived.at(name); }

private:
    tyr::formalism::DomainView m_domain;
    ext_constructors::ConstructorContext m_context;
    FeatureResolver* m_features;
    urd::Store<urd::map<std::string, urd::index<ydl::Relation>>, urd::sorted> m_derived;
    mutable runir::kr::relational::expression::Builder m_expression_builder;
    urd::Store<urd::sequence<urd::index<expression::Query<>>>> m_inputs;
    urd::Store<urd::map<ygg::uint_t, urd::index<ydl::Relation>>, urd::sorted> m_input_relations;  ///< By input query index.
    urd::Store<urd::map<std::string, ygg::uint_t>, urd::sorted> m_variables;
    urd::Store<urd::sequence<urd::index<ydl::Rule>>> m_rules;

    ydl::Repository& datalog() { return m_context.references()->repository->get<runir::kr::datalog::Repository>(); }

    expression::Repository& expressions() const { return m_context.references()->repository->get<expression::Repository>(); }

    /// Where the input slots' queries are built.
    ext_constructors::QueryContext queries() const { return ext_constructors::QueryContext(expressions(), m_expression_builder, m_context); }

    /// A variable, a number (digits), or an object constant.
    ydl::Term term(const runir::kr::description_logic::grammar::ast::Identifier& name)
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

    ydl::AtomView atom(const runir::kr::description_logic::grammar::ast::Identifier& name, const urd::Store<urd::sequence<runir::kr::description_logic::grammar::ast::Identifier>>& terms, urd::index<ydl::Relation> relation)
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

    urd::index<ydl::Relation> head_relation(const runir::kr::description_logic::grammar::ast::Identifier& name)
    {
        const auto it = m_derived.find(name.text);
        if (it == m_derived.end())
            m_context.diagnostics().throw_at(name, InvalidExpressionError("Not a Datalog head: " + name.text));
        return it->second;
    }

    /// The columns _0, ..., _{arity - 1} of an input query, read positionally.
    [[nodiscard]] urd::Store<urd::sequence<urd::child<expression::QueryColumn, expression::Repository>>> columns(size_t arity) const
    {
        auto names = urd::Store<urd::sequence<runir::kr::description_logic::grammar::ast::Identifier>>(arity);
        for (size_t i = 0; i < arity; ++i)
            names[i].text = "_" + std::to_string(i);
        return constructors::parse_columns(names, queries());
    }

    template<typename Tag>
    [[nodiscard]] urd::index<expression::Query<>> query(urd::index<expression::Query<Tag>> index) const
    { return constructors::intern_query(queries(), index).index(); }

    /// The input relation of an input query, a new input slot for a new query.
    urd::index<ydl::Relation> input(urd::index<expression::Query<>> query, const std::string& name)
    {
        if (const auto it = m_input_relations.find(query.value); it != m_input_relations.end())
            return it->second;
        auto data = std::make_unique<urd::data<ydl::Relation>>();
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
    urd::index<ydl::Relation> predicate(const runir::kr::description_logic::grammar::ast::Identifier& name, size_t arity, bool goal, bool polarity = true)
    {
        const auto make = [&]<typename T>(T, auto predicate) -> urd::index<expression::Query<>>
        {
            if (goal)
            {
                auto data = constructors::checkout<expression::Query<expression::AtomicGoalTag<T>>>(queries());
                constructors::take(data->predicate, predicate);
                data->polarity = polarity;
                data->columns = columns(arity);
                return query(constructors::intern(queries(), *data).index());
            }
            auto data = constructors::checkout<expression::Query<expression::AtomicStateTag<T>>>(queries());
            constructors::take(data->predicate, predicate);
            data->columns = columns(arity);
            return query(constructors::intern(queries(), *data).index());
        };
        const auto index = runir::kr::parser::resolve_predicate(m_domain, name, arity, goal ? "goal atom" : "atom", m_context.diagnostics(), make);
        return input(index, (goal ? (polarity ? "goal " : "goal not ") : "") + name.text);
    }

    /// A concept or role register or argument of the module, as the constructor that reads it.
    [[nodiscard]] std::optional<FeatureReference> module_reference(const runir::kr::description_logic::grammar::ast::Identifier& name) const
    {
        const auto& references = *m_context.references();
        const auto find = [&](const auto& table) -> std::optional<std::decay_t<decltype(table.by_name.begin()->second)>>
        {
            const auto it = table.by_name.find(name.text);
            return it == table.by_name.end() ? std::nullopt : std::optional(it->second);
        };
        // The DL input bound to the register or argument.
        const auto reading = [&]<typename Category>(auto reference) -> FeatureReference
        { return ext_constructors::bind_input<Category>(reference, references, m_context).index(); };
        if (const auto r = find(references.concept_registers))
            return reading.template operator()<description_logic::ConceptTag>(*r);
        if (const auto r = find(references.role_registers))
            return reading.template operator()<description_logic::RoleTag>(*r);
        if (const auto r = find(references.concept_arguments))
            return reading.template operator()<description_logic::ConceptTag>(*r);
        if (const auto r = find(references.role_arguments))
            return reading.template operator()<description_logic::RoleTag>(*r);
        if (const auto r = find(references.boolean_arguments))
            return ext_constructors::intern_indexical_feature<description_logic::BooleanTag>(*r, references);
        if (const auto r = find(references.numerical_arguments))
            return ext_constructors::intern_indexical_feature<description_logic::NumericalTag>(*r, references);
        return std::nullopt;
    }

    /// The relation of a body atom: a head, a feature, a register or argument of the module, or a domain predicate.
    urd::index<ydl::Relation> body_relation(const runir::kr::description_logic::grammar::ast::Identifier& name, size_t arity)
    {
        if (const auto it = m_derived.find(name.text); it != m_derived.end())
            return it->second;
        auto feature = m_features->resolve(name);
        if (!feature)
            feature = module_reference(name);
        if (feature)
        {
            auto& repository = *m_context.references()->repository;
            auto& builder = *m_context.references()->builder;
            // An input of Tag bound to `feature`, of `arity` columns.
            const auto bound = [&]<typename Tag, typename FeatureTag>(Tag, urd::index<runir::kr::features::Feature<FeatureTag>> feature, size_t arity)
            {
                auto data = constructors::checkout<expression::Query<Tag>>(queries());
                data->feature = expression::InputIdentifier<Tag>(feature.value);
                data->columns = columns(arity);
                return query(constructors::intern(queries(), *data).index());
            };
            // A feature that reads the program's heads cannot be read by its rules.
            const auto reads_heads = [&]<typename FeatureTag>(urd::index<runir::kr::features::Feature<FeatureTag>> feature)
            {
                return std::visit([]<typename Concrete>(Concrete)
                                  { return std::same_as<typename Concrete::value_type, runir::kr::datalog::adaptors::ConcreteFeature<FeatureTag>>; },
                                  repository.view(feature).variant());
            };
            const auto index = std::visit(
                [&]<typename T>(urd::index<T> resolved) -> urd::index<expression::Query<>>
                {
                    if constexpr (std::same_as<T, description_logic::Constructor<description_logic::ConceptTag>>)
                        return bound(expression::QueryConceptTag {},
                                     ext_constructors::intern_feature<runir::kr::features::RelationTag>(resolved, "", repository, builder).index(),
                                     1);
                    else if constexpr (std::same_as<T, description_logic::Constructor<description_logic::RoleTag>>)
                        return bound(expression::QueryRoleTag {},
                                     ext_constructors::intern_feature<runir::kr::features::RelationTag>(resolved, "", repository, builder).index(),
                                     2);
                    else if constexpr (std::same_as<T, runir::kr::features::Feature<description_logic::BooleanTag>>)
                    {
                        if (reads_heads(resolved))
                            m_context.diagnostics().throw_at(
                                name,
                                InvalidExpressionError("A Datalog rule reads " + name.text + ", a feature that reads the program's heads; define it as a rule."));
                        return bound(expression::QueryBooleanTag {}, resolved, 0);
                    }
                    else if constexpr (std::same_as<T, runir::kr::features::Feature<description_logic::NumericalTag>>)
                    {
                        if (reads_heads(resolved))
                            m_context.diagnostics().throw_at(
                                name,
                                InvalidExpressionError("A Datalog rule reads " + name.text + ", a feature that reads the program's heads; define it as a rule."));
                        return bound(expression::QueryNumericalTag {}, resolved, 1);
                    }
                    else
                    {
                        // A relational feature's query is read as it is; other features (Datalog heads) read the
                        // program's heads.
                        if constexpr (std::same_as<T, runir::kr::features::Feature<runir::kr::features::RelationTag>>)
                        {
                            const auto relational = std::visit(
                                []<typename Concrete>(Concrete concrete) -> std::optional<urd::index<expression::Query<>>>
                                {
                                    if constexpr (std::same_as<typename Concrete::value_type,
                                                               runir::kr::relational::adaptors::ConcreteFeature<runir::kr::features::RelationTag>>)
                                        return concrete.query().index();
                                    else
                                        return std::nullopt;
                                },
                                repository.view(resolved).variant());
                            if (relational)
                                return *relational;
                        }
                        m_context.diagnostics().throw_at(
                            name,
                            InvalidExpressionError("A Datalog rule reads " + name.text + ", a feature that reads the program's heads; define it as a rule."));
                    }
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
                               runir::kr::description_logic::Repository& repository,
                               runir::kr::description_logic::Builder& builder,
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

void DatalogSection::build(const runir::kr::description_logic::grammar::ast::Identifier& reference)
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

std::optional<HeadReference> DatalogSection::head(const runir::kr::description_logic::grammar::ast::Identifier& name)
{
    if (!m_arities.contains(name.text))
        return std::nullopt;
    if (m_building)
        m_diagnostics->throw_at(
            name,
            InvalidExpressionError("Head " + name.text + ": a Datalog rule reads a feature that reads the program's heads; define that feature as a rule."));
    if (!m_built)
        build(name);
    const auto program = m_programs.find(name.text);
    if (program == m_programs.end())
        throw std::logic_error("Head " + name.text + ": the head was not found among the heads that features read.");
    return HeadReference { program->second, m_heads.at(name.text) };
}

void DatalogSection::validate(const runir::kr::description_logic::grammar::ast::Identifier& reference)
{
    if (m_rules && !m_built)
        build(reference);
}

}  // namespace runir::kr::parser::datalog

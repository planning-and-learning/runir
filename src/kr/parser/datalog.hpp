// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SRC_KR_PARSER_DATALOG_HPP_
#define RUNIR_SRC_KR_PARSER_DATALOG_HPP_

#include "runir/kr/datalog/adaptors/declarations.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include <yggdrasil/diagnostics/x3.hpp>
#include "runir/kr/policy/syntax/ast/ast.hpp"

#include <functional>
#include <optional>
#include <runir/kr/datalog/declarations.hpp>
#include <string>
#include <tyr/formalism/repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/maps/flat_map.hpp>
#include <urd/repr/maps/unordered_flat_map.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/repr/values/flat_set.hpp>
#include <urd/store.hpp>
#include <variant>

/// Names in policies: features that DL expressions and Datalog rules read, and the heads of the :datalog section.
namespace runir::kr::parser::ext_constructors
{
struct ModuleReferences;
}

namespace runir::kr::parser::datalog
{

using FeatureReference = std::variant<urd::index<runir::kr::description_logic::Constructor<runir::kr::description_logic::ConceptTag>>,
                                      urd::index<runir::kr::description_logic::Constructor<runir::kr::description_logic::RoleTag>>,
                                      urd::index<runir::kr::features::Feature<runir::kr::features::RelationTag>>,
                                      urd::index<runir::kr::features::Feature<runir::kr::description_logic::BooleanTag>>,
                                      urd::index<runir::kr::features::Feature<runir::kr::description_logic::NumericalTag>>>;

struct HeadReference
{
    urd::index<runir::kr::datalog::adaptors::Program> program;
    urd::index<runir::kr::datalog::Relation> relation;
};

/// Features by name, each parsed at its first reference: a feature that reaches itself through references is an error.
class FeatureResolver
{
public:
    explicit FeatureResolver(const ygg::diagnostics::DiagnosticContext& diagnostics) : m_diagnostics(&diagnostics) {}

    void declare(const runir::kr::description_logic::grammar::ast::Identifier& name, std::function<FeatureReference()> parse);
    std::optional<FeatureReference> resolve(const runir::kr::description_logic::grammar::ast::Identifier& name);

private:
    struct Entry
    {
        std::function<FeatureReference()> parse;
        std::optional<FeatureReference> value;
        bool in_progress = false;
    };

    const ygg::diagnostics::DiagnosticContext* m_diagnostics;
    urd::Store<urd::map<std::string, Entry>> m_entries;
    urd::Store<urd::sequence<std::string>> m_stack;
};

using DatalogRules = urd::Store<urd::sequence<runir::kr::policy::ast::DatalogRule>>;

/// The :datalog section of a module: rules that read domain predicates, goal atoms ((goal p t...)), the module's
/// registers and arguments, and features, built at the first head a feature reads into one program per head that features
/// read. A rule may not read a feature that reads the section's heads.
class DatalogSection
{
public:
    DatalogSection(const DatalogRules* rules,
                   urd::Store<urd::set<std::string>, urd::sorted> read_heads,
                   tyr::formalism::DomainView domain,
                   runir::kr::description_logic::Repository& repository,
                   runir::kr::description_logic::Builder& builder,
                   FeatureResolver& features,
                   const ext_constructors::ModuleReferences& references,
                   const ygg::diagnostics::DiagnosticContext& diagnostics);

    [[nodiscard]] bool defines(const std::string& name) const { return m_arities.contains(name); }

    /// The arity of a head the section defines (nullopt for another name).
    [[nodiscard]] std::optional<size_t> arity(const std::string& name) const
    {
        const auto it = m_arities.find(name);
        return it == m_arities.end() ? std::nullopt : std::optional<size_t>(it->second);
    }

    std::optional<HeadReference> head(const runir::kr::description_logic::grammar::ast::Identifier& name);
    /// Builds the program if no feature read a head, so that every rule is checked; `reference` locates errors.
    void validate(const runir::kr::description_logic::grammar::ast::Identifier& reference);

private:
    const DatalogRules* m_rules;
    urd::Store<urd::set<std::string>, urd::sorted> m_weighted;
    /// The heads that features read, the programs' outputs.
    urd::Store<urd::set<std::string>, urd::sorted> m_read_heads;
    tyr::formalism::DomainView m_domain;
    runir::kr::description_logic::Repository* m_repository;
    runir::kr::description_logic::Builder* m_builder;
    FeatureResolver* m_features;
    const ext_constructors::ModuleReferences* m_references;
    const ygg::diagnostics::DiagnosticContext* m_diagnostics;
    urd::Store<urd::map<std::string, size_t>, urd::sorted> m_arities;
    bool m_building = false;
    bool m_built = false;
    /// Per head that a feature reads, its program (ProgramTranslator::finish).
    urd::Store<urd::map<std::string, urd::index<runir::kr::datalog::adaptors::Program>>, urd::sorted> m_programs;
    urd::Store<urd::map<std::string, urd::index<runir::kr::datalog::Relation>>> m_heads;

    void build(const runir::kr::description_logic::grammar::ast::Identifier& reference);
};

}  // namespace runir::kr::parser::datalog

#endif

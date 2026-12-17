// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SRC_KR_DATALOG_OUTPUTS_SYNTAX_AST_BUILDER_HPP_
#define RUNIR_SRC_KR_DATALOG_OUTPUTS_SYNTAX_AST_BUILDER_HPP_

#include "runir/kr/datalog/outputs/declarations.hpp"
#include "runir/kr/description_logic/declarations.hpp"
#include "kr/features/syntax/ast_context.hpp"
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

/// The :datalog section of a module: its heads, read by features.
namespace runir::kr::datalog::outputs
{

using runir::kr::features::FeatureReference;

struct HeadReference
{
    urd::index<runir::kr::datalog::outputs::Program> program;
    urd::index<runir::kr::datalog::RelationSymbol> relation;
};

using DatalogRules = urd::Store<urd::sequence<runir::kr::policy::ast::DatalogRule>>;

/// The :datalog section of a module: rules that read domain predicates, goal atoms ((goal p t...)), the module's
/// registers and arguments, and features, built (once what its rules read is built) into one program per head that
/// features read. A rule may not read a feature that reads the section's heads.
class DatalogSection
{
public:
    DatalogSection(const DatalogRules* rules,
                   urd::Store<urd::set<std::string>, urd::sorted> read_heads,
                   tyr::formalism::DomainView domain,
                   const ygg::diagnostics::DiagnosticContext& diagnostics);

    [[nodiscard]] bool defines(const std::string& name) const { return m_arities.contains(name); }

    /// The arity of a head the section defines (nullopt for another name).
    [[nodiscard]] std::optional<size_t> arity(const std::string& name) const
    {
        const auto it = m_arities.find(name);
        return it == m_arities.end() ? std::nullopt : std::optional<size_t>(it->second);
    }

    /// The names the rules read that are not heads: features, registers, arguments and predicates. What they name is
    /// built before the section.
    [[nodiscard]] urd::Store<urd::set<std::string>, urd::sorted> read_names() const;

    /// Builds the programs, reading `names`; `reference` locates errors of the program as a whole.
    void build(const runir::kr::features::Names& names,
               runir::kr::features::Repository& repository,
               runir::kr::features::LanguageBuilders& builders,
               const runir::kr::features::ast::Identifier& reference);

    /// A head the section defines, once built (nullopt for another name).
    [[nodiscard]] std::optional<HeadReference> head(const runir::kr::features::ast::Identifier& name) const;

private:
    const DatalogRules* m_rules;
    urd::Store<urd::set<std::string>, urd::sorted> m_weighted;
    /// The heads that features read, the programs' outputs.
    urd::Store<urd::set<std::string>, urd::sorted> m_read_heads;
    tyr::formalism::DomainView m_domain;
    const ygg::diagnostics::DiagnosticContext* m_diagnostics;
    urd::Store<urd::map<std::string, size_t>, urd::sorted> m_arities;
    /// Per head that a feature reads, its program (ProgramTranslator::finish).
    urd::Store<urd::map<std::string, urd::index<runir::kr::datalog::outputs::Program>>, urd::sorted> m_programs;
    urd::Store<urd::map<std::string, urd::index<runir::kr::datalog::RelationSymbol>>> m_heads;
};

/// A feature that reads a head of the section, named `symbol`: a set of object tuples of the head's arity, a Boolean
/// over a nullary head, or a numerical over a unary one (its least value).
template<runir::kr::features::FeatureTag Category>
runir::kr::features::FeatureReference build_feature(const runir::kr::policy::ast::HeadFeature<Category>& feature,
                                                    const runir::kr::features::ast::Identifier& symbol,
                                                    const DatalogSection& section,
                                                    runir::kr::features::Repository& repository,
                                                    runir::kr::features::Builder& builder,
                                                    const ygg::diagnostics::DiagnosticContext& diagnostics);

}  // namespace runir::kr::datalog::outputs

#endif

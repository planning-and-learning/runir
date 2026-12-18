// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SRC_KR_FEATURES_SYNTAX_RESOLUTION_HPP_
#define RUNIR_SRC_KR_FEATURES_SYNTAX_RESOLUTION_HPP_

#include "runir/kr/errors.hpp"
#include "runir/kr/features/syntax/ast/ast_fwd.hpp"

#include <tyr/formalism/planning/declarations.hpp>
#include <tyr/formalism/repository.hpp>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/diagnostics/x3.hpp>

namespace runir::kr::features
{

/// A predicate by name: make(kind, predicate) for the first static, fluent or derived predicate of that name.
template<typename Make>
auto resolve_predicate(tyr::formalism::DomainView domain,
                       const runir::kr::features::ast::Identifier& name,
                       const ygg::diagnostics::DiagnosticContext& diagnostics,
                       Make make)
{
    for (auto predicate : domain.template predicates<tyr::formalism::StaticTag>())
        if (predicate.name() == name.text)
            return make(tyr::formalism::StaticTag {}, predicate);
    for (auto predicate : domain.template predicates<tyr::formalism::FluentTag>())
        if (predicate.name() == name.text)
            return make(tyr::formalism::FluentTag {}, predicate);
    for (auto predicate : domain.template predicates<tyr::formalism::DerivedTag>())
        if (predicate.name() == name.text)
            return make(tyr::formalism::DerivedTag {}, predicate);
    diagnostics.throw_at(name, UndefinedSymbolError("predicate", name.text));
}

inline tyr::formalism::ObjectView
require_object(tyr::formalism::DomainView domain, const runir::kr::features::ast::Identifier& name, const ygg::diagnostics::DiagnosticContext& diagnostics)
{
    for (auto object : domain.constants())
        if (object.name() == name.text)
            return object;

    diagnostics.throw_at(name, UndefinedSymbolError("constant", name.text));
}

/// The constants of these names, appended to a builder's list of object children.
template<typename Identifier>
void append_objects(tyr::formalism::DomainView domain,
                    const urd::Store<urd::sequence<Identifier>>& names,
                    const ygg::diagnostics::DiagnosticContext& diagnostics,
                    urd::Store<urd::sequence<urd::child<tyr::formalism::Object, tyr::formalism::Repository>>>& result)
{
    result.reserve(result.size() + names.size());
    for (const auto& name : names)
        urd::append(result, require_object(domain, name, diagnostics));
}

}  // namespace runir::kr::features

#endif

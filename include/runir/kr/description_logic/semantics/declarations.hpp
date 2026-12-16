// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_SEMANTICS_DECLARATIONS_HPP_
#define RUNIR_SEMANTICS_DECLARATIONS_HPP_

#include "runir/kr/description_logic/declarations.hpp"

#include <boost/mp11.hpp>
#include <concepts>
#include <cstddef>
#include <memory>
#include <ranges>
#include <span>
#include <tyr/formalism/declarations.hpp>
#include <urd/elements/concepts.hpp>
#include <urd/elements/flat_containers_decl.hpp>
#include <urd/elements/out_of_line.hpp>
#include <variant>
#include <vector>
#include <yggdrasil/formalism/free_relations.hpp>

namespace runir::kr::description_logic::semantics
{

struct RegisterValues
{
    using storage = urd::interned;
    static constexpr auto name = "RegisterValues";
};

struct CallArguments
{
    using storage = urd::interned;
    static constexpr auto name = "CallArguments";
};

template<ValueCategoryTag Category>
struct Denotation
{
    static constexpr std::string_view name = urd::joined_name<"Denotation", Category::name>;
    using storage = urd::interned;
};

/// A concept's or role's values as its record holds them: its words (denotation_storage.hpp).
template<ConceptOrRoleTag Category>
struct DenotationWords;

using DenotationTypes = boost::mp11::mp_list<Denotation<BooleanTag>, Denotation<NumericalTag>, Denotation<ConceptTag>, Denotation<RoleTag>>;
static_assert(boost::mp11::mp_is_set<DenotationTypes>::value, "runir::kr::description_logic::semantics::DenotationTypes: each type once");
using DenotationRecordTypes = boost::mp11::mp_append<DenotationTypes, boost::mp11::mp_list<RegisterValues, CallArguments>>;
static_assert(boost::mp11::mp_is_set<DenotationRecordTypes>::value, "runir::kr::description_logic::semantics::DenotationRecordTypes: each type once");

class Builder;
class DenotationRepository;
class EvaluationWorkspace;

class DenotationCaches;
class EvaluationStorage;

using RegisterValuesView = urd::index_view<RegisterValues, DenotationRepository>;
using CallArgumentsView = urd::index_view<CallArguments, DenotationRepository>;
/// Registers being built, borrowed: read through the denotation repository that interns them (each object through the
/// planning repository, as its child says).
using RegisterValuesBuilderView = urd::borrowed_view<RegisterValues, DenotationRepository, urd::builder<RegisterValues, DenotationRepository>>;
/// A register record before it is interned, borrowed: read through the denotation repository.
using RegisterValuesDataView = urd::borrowed_view<RegisterValues, DenotationRepository>;
/// Registers as a child holds them, read: the view of its form (interned, built, or a record not interned yet).
using RegisterValuesChild = std::variant<RegisterValuesView, RegisterValuesBuilderView, RegisterValuesDataView>;

template<ValueCategoryTag Category>
using DenotationView = urd::index_view<Denotation<Category>, DenotationRepository>;

/// A denotation being computed: read through the denotation repository that interns it.
template<ValueCategoryTag Category>
using DenotationBuilder = urd::builder<Denotation<Category>, DenotationRepository>;

template<ValueCategoryTag Category>
using DenotationBuilderView = urd::borrowed_view<Denotation<Category>, DenotationRepository, DenotationBuilder<Category>>;

using ConceptDenotationView = DenotationView<ConceptTag>;
using DenotationRepositoryPtr = std::shared_ptr<DenotationRepository>;

}

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/description_logic/semantics/formatter.cpp: a source writing or comparing a record calls them instead of compiling them for every record
/// below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::description_logic::semantics::DenotationRepository>
{
    using kinds = runir::kr::description_logic::semantics::DenotationRecordTypes;
};

#endif

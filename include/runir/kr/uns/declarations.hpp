// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_UNS_DECLARATIONS_HPP_
#define RUNIR_KR_UNS_DECLARATIONS_HPP_

#include "runir/kr/declarations.hpp"
#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/ps/declarations.hpp"
#include "runir/kr/ps/dl/declarations.hpp"
#include "runir/kr/ps/family_traits.hpp"

#include <boost/mp11.hpp>
#include <memory>
#include <urd/elements/flat_containers_decl.hpp>
#include <urd/elements/out_of_line.hpp>

namespace runir::kr::uns
{

// A literal of the classifier DNF: a boolean feature together with a polarity.
struct ClassifierLiteral
{
    using storage = urd::interned;
    static constexpr auto name = "ClassifierLiteral";
};

// A clause of the classifier DNF: a conjunction of literals.
struct ClassifierClause
{
    using storage = urd::interned;
    static constexpr auto name = "ClassifierClause";
};

// A classifier: named boolean features + a DNF (disjunction of clauses) over those features.
struct Classifier
{
    using storage = urd::interned;
    static constexpr auto name = "Classifier";
    static constexpr auto keyword = "classifier";
};

using RepositoryTypes =
    boost::mp11::mp_append<runir::kr::ps::PsFeatureTypes<runir::kr::UnsFamilyTag>, boost::mp11::mp_list<ClassifierLiteral, ClassifierClause, Classifier>>;
/// The family's records (repository.hpp), a class of its own.
class Repository;
using RepositoryPtr = std::shared_ptr<Repository>;

using ClassifierLiteralView = urd::index_view<runir::kr::uns::ClassifierLiteral, Repository>;
using ClassifierClauseView = urd::index_view<runir::kr::uns::ClassifierClause, Repository>;
using ClassifierView = urd::index_view<runir::kr::uns::Classifier, Repository>;

}  // namespace runir::kr::uns

namespace runir::kr::uns::dl
{

using BooleanFeatureView = urd::index_view<runir::kr::ps::Feature<runir::kr::UnsFamilyTag, runir::kr::dl::BooleanTag>, Repository>;
using ConcreteBooleanFeatureView = urd::index_view<runir::kr::ps::ConcreteFeature<runir::kr::UnsFamilyTag, runir::kr::dl::BooleanTag>, Repository>;

}  // namespace runir::kr::uns::dl

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/uns/formatter.cpp: a source writing or comparing a record calls them instead of compiling them for every record
/// below it (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::uns::Repository>
{
    using kinds = runir::kr::uns::RepositoryTypes;
};

#endif

// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_CLASSIFIER_DECLARATIONS_HPP_
#define RUNIR_KR_CLASSIFIER_DECLARATIONS_HPP_

#include "runir/kr/declarations.hpp"
#include "runir/kr/description_logic/declarations.hpp"

#include <boost/mp11.hpp>
#include <memory>
#include <urd/elements/flat_containers_decl.hpp>

namespace runir::kr::classifier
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

/// The classifiers' kinds, the records of the classifier repository.
using RepositoryTypes = boost::mp11::mp_list<ClassifierLiteral, ClassifierClause, Classifier>;
/// The classifiers' records (syntax/repository.hpp).
class Repository;
using RepositoryPtr = std::shared_ptr<Repository>;

using ClassifierLiteralView = urd::index_view<runir::kr::classifier::ClassifierLiteral, Repository>;
using ClassifierClauseView = urd::index_view<runir::kr::classifier::ClassifierClause, Repository>;
using ClassifierView = urd::index_view<runir::kr::classifier::Classifier, Repository>;

}  // namespace runir::kr::classifier

/// The repository's builders, of its kinds, are written (as are their views), compared and hashed out of line, in
/// src/kr/classifier/syntax/repository.cpp (urd/elements/out_of_line.hpp).
template<>
struct urd::out_of_line<runir::kr::classifier::Repository>
{
    using kinds = runir::kr::classifier::RepositoryTypes;
};

#endif

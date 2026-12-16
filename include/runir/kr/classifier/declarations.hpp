// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_CLASSIFIER_DECLARATIONS_HPP_
#define RUNIR_KR_CLASSIFIER_DECLARATIONS_HPP_

#include "runir/kr/declarations.hpp"
#include "runir/kr/description_logic/declarations.hpp"

#include <boost/mp11.hpp>
#include <urd/elements/flat_containers_decl.hpp>

namespace runir::kr::policy
{
class Repository;
}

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

/// The classifiers' kinds, records of the policy repository (policy/declarations.hpp).
using ClassifierTypes = boost::mp11::mp_list<ClassifierLiteral, ClassifierClause, Classifier>;

using ClassifierLiteralView = urd::index_view<runir::kr::classifier::ClassifierLiteral, runir::kr::policy::Repository>;
using ClassifierClauseView = urd::index_view<runir::kr::classifier::ClassifierClause, runir::kr::policy::Repository>;
using ClassifierView = urd::index_view<runir::kr::classifier::Classifier, runir::kr::policy::Repository>;

}  // namespace runir::kr::classifier

#endif

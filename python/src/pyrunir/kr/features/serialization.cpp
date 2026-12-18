// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/features/module.hpp"

#include <boost/mp11/algorithm.hpp>
#include <runir/kr/features/syntax/formatter.hpp>
#include <runir/kr/features/semantics/value_repository.hpp>
#include <runir/kr/features/syntax/repository.hpp>
#include <yggdrasil/python/serialization.hpp>

namespace runir::kr::features
{
/// The records of the features repository and of the language repositories it nests (DL and relational expressions
/// bind their syntax's own; of Datalog only its output records: programs hold terms, comparisons and arithmetic with no
/// serialized form), and the value repository's rows and their schemas (registers, call arguments and values of program
/// states).
void bind_serialization()
{
    ygg::python::bind_serialization(boost::mp11::mp_append<ygg::python::index_views<Repository, RepositoryTypes>,
                                                           ygg::python::index_views<runir::kr::atoms::Repository, runir::kr::atoms::RepositoryTypes>,
                                                           ygg::python::index_views<runir::kr::indexicals::Repository, runir::kr::indexicals::RepositoryTypes>,
                                                           ygg::python::index_views<runir::kr::measures::Repository, runir::kr::measures::RepositoryTypes>,
                                                           ygg::python::index_views<runir::kr::arithmetic::Repository, runir::kr::arithmetic::RepositoryTypes>,
                                                           ygg::python::index_views<runir::kr::propositional::Repository, runir::kr::propositional::RepositoryTypes>,
                                                           ygg::python::index_views<runir::kr::description_logic::Repository,
                                                                                    boost::mp11::mp_transform<runir::kr::description_logic::outputs::ConcreteFeature,
                                                                                                              runir::kr::description_logic::outputs::Categories>>,
                                                           ygg::python::index_views<runir::kr::datalog::Repository,
                                                                                    boost::mp11::mp_append<runir::kr::datalog::outputs::RecordTypes,
                                                                                                           boost::mp11::mp_transform<runir::kr::datalog::outputs::ConcreteFeature,
                                                                                                                                     runir::kr::datalog::outputs::Categories>>>,
                                                           ygg::python::index_views<ValueRepository, boost::mp11::mp_list<ygg::Schema, ValueRow>>> {});
}
}  // namespace runir::kr::features

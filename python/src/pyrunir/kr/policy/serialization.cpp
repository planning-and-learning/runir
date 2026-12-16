// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/description_logic/serialization.hpp"

#include "module.hpp"

#include <runir/kr/relational/expression/syntax/query_view.hpp>
#include <runir/kr/description_logic/syntax/record_view.hpp>
#include <runir/kr/policy/semantics/execution_view.hpp>
#include <runir/kr/policy/syntax/formatter.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/policy/syntax/reset_pair_view.hpp>
#include <runir/kr/policy/syntax/xcondition_view.hpp>
#include <runir/kr/policy/syntax/xeffect_view.hpp>
#include <runir/kr/classifier/syntax/classifier_view.hpp>
#include <runir/kr/classifier/syntax/classifier_view.hpp>
#include <runir/kr/policy/semantics/program_proof_graph.hpp>
#include <tyr/formalism/planning/formatter.hpp>
#include <tyr/planning/states/state_view.hpp>

namespace runir::kr::policy
{
void bind_serialization()
{
    // Its proof graphs and their labels besides.
    using Graphs = boost::mp11::mp_list<urd::data<runir::kr::policy::ProgramProofVertexLabel<tyr::GroundTag>>,
                                        urd::data<runir::kr::policy::ProgramProofVertexLabel<tyr::LiftedTag>>,
                                        urd::data<runir::kr::policy::ProgramProofEdgeLabel>,
                                        runir::kr::policy::ProgramProofGraph<tyr::GroundTag>,
                                        runir::kr::policy::ProgramProofGraph<tyr::LiftedTag>>;
    // The views of the values its records hold besides (a module's reset pairs).
    ygg::python::bind_serialization(
        boost::mp11::mp_append<boost::mp11::mp_push_back<ygg::python::index_views<runir::kr::policy::Repository, runir::kr::policy::RepositoryTypes>, runir::kr::policy::ResetPairView>,
                               Graphs> {});
}
}  // namespace runir::kr::policy

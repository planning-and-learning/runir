// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/dl/serialization.hpp"

#include "module.hpp"

#include <runir/kr/dl/query_view.hpp>
#include <runir/kr/dl/record_view.hpp>
#include <runir/kr/policy/execution_view.hpp>
#include <runir/kr/policy/formatter.hpp>
#include <runir/kr/policy/repository.hpp>
#include <runir/kr/policy/reset_pair_view.hpp>
#include <runir/kr/policy/xcondition_view.hpp>
#include <runir/kr/policy/xeffect_view.hpp>
#include <runir/kr/uns/classifier_view.hpp>
#include <runir/kr/uns/formatter.hpp>
#include <runir/kr/policy/program_proof_graph.hpp>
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

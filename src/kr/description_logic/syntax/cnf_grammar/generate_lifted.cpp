// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "generate_impl.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/generate.hpp"

#include <tyr/planning/tasks/lifted/task.hpp>

namespace runir::kr::description_logic::cnf_grammar
{

template GenerateResultsFor generate<tyr::LiftedTag>(GrammarView,
                                                     const urd::Store<urd::sequence<tyr::planning::StateView<tyr::LiftedTag>>>&,
                                                     runir::kr::description_logic::Repository&,
                                                     runir::kr::description_logic::semantics::DenotationRepository&,
                                                     const GenerateOptions&);

}

// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "generate_impl.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/generate.hpp"

#include <tyr/planning/tasks/ground/task.hpp>

namespace runir::kr::dl::cnf_grammar
{

template GenerateResultsFor generate<tyr::GroundTag>(GrammarView,
                                                     const urd::Store<urd::sequence<tyr::planning::StateView<tyr::GroundTag>>>&,
                                                     runir::kr::dl::ConstructorRepository&,
                                                     runir::kr::dl::semantics::DenotationRepository&,
                                                     const GenerateOptions&);

}

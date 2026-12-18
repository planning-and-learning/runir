// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The evaluation of the propositional features, instantiated once per task kind and category (the extern lists in
// runir/kr/propositional/outputs/semantics/evaluation.hpp).

#include "runir/kr/propositional/outputs/semantics/evaluation.hpp"

template runir::kr::features::Read<runir::kr::features::BooleanTag>
runir::kr::features::read_feature<tyr::GroundTag,
                                  runir::kr::features::BooleanTag,
                                  runir::kr::propositional::outputs::Units,
                                  runir::kr::propositional::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>>(
    runir::kr::propositional::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>,
    runir::kr::features::UnitContext<runir::kr::propositional::outputs::Units, tyr::GroundTag>&);
template runir::kr::features::Read<runir::kr::features::BooleanTag>
runir::kr::features::read_feature<tyr::LiftedTag,
                                  runir::kr::features::BooleanTag,
                                  runir::kr::propositional::outputs::Units,
                                  runir::kr::propositional::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>>(
    runir::kr::propositional::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>,
    runir::kr::features::UnitContext<runir::kr::propositional::outputs::Units, tyr::LiftedTag>&);

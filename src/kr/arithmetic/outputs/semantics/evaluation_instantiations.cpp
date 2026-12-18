// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The evaluation of the arithmetic features, instantiated once per task kind and category (the extern lists in
// runir/kr/arithmetic/outputs/semantics/evaluation.hpp).

#include "runir/kr/arithmetic/outputs/semantics/evaluation.hpp"

template runir::kr::features::Read<runir::kr::features::BooleanTag>
runir::kr::features::read_feature<tyr::GroundTag,
                                  runir::kr::features::BooleanTag,
                                  runir::kr::arithmetic::outputs::Units,
                                  runir::kr::arithmetic::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>>(
    runir::kr::arithmetic::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>,
    runir::kr::features::UnitContext<runir::kr::arithmetic::outputs::Units, tyr::GroundTag>&);
template runir::kr::features::Read<runir::kr::features::NumericalTag>
runir::kr::features::read_feature<tyr::GroundTag,
                                  runir::kr::features::NumericalTag,
                                  runir::kr::arithmetic::outputs::Units,
                                  runir::kr::arithmetic::outputs::ConcreteFeatureView<runir::kr::features::NumericalTag>>(
    runir::kr::arithmetic::outputs::ConcreteFeatureView<runir::kr::features::NumericalTag>,
    runir::kr::features::UnitContext<runir::kr::arithmetic::outputs::Units, tyr::GroundTag>&);
template runir::kr::features::Read<runir::kr::features::BooleanTag>
runir::kr::features::read_feature<tyr::LiftedTag,
                                  runir::kr::features::BooleanTag,
                                  runir::kr::arithmetic::outputs::Units,
                                  runir::kr::arithmetic::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>>(
    runir::kr::arithmetic::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>,
    runir::kr::features::UnitContext<runir::kr::arithmetic::outputs::Units, tyr::LiftedTag>&);
template runir::kr::features::Read<runir::kr::features::NumericalTag>
runir::kr::features::read_feature<tyr::LiftedTag,
                                  runir::kr::features::NumericalTag,
                                  runir::kr::arithmetic::outputs::Units,
                                  runir::kr::arithmetic::outputs::ConcreteFeatureView<runir::kr::features::NumericalTag>>(
    runir::kr::arithmetic::outputs::ConcreteFeatureView<runir::kr::features::NumericalTag>,
    runir::kr::features::UnitContext<runir::kr::arithmetic::outputs::Units, tyr::LiftedTag>&);

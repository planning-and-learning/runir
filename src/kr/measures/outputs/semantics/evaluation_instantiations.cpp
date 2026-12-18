// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The evaluation of the measures features, instantiated once per task kind and category (the extern lists in
// runir/kr/measures/outputs/semantics/evaluation.hpp).

#include "runir/kr/measures/outputs/semantics/evaluation.hpp"

template runir::kr::features::Read<runir::kr::features::BooleanTag>
runir::kr::features::read_feature<tyr::GroundTag,
                                  runir::kr::features::BooleanTag,
                                  runir::kr::measures::outputs::Units,
                                  runir::kr::measures::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>>(
    runir::kr::measures::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>,
    runir::kr::features::UnitContext<runir::kr::measures::outputs::Units, tyr::GroundTag>&);
template runir::kr::features::Read<runir::kr::features::NumericalTag>
runir::kr::features::read_feature<tyr::GroundTag,
                                  runir::kr::features::NumericalTag,
                                  runir::kr::measures::outputs::Units,
                                  runir::kr::measures::outputs::ConcreteFeatureView<runir::kr::features::NumericalTag>>(
    runir::kr::measures::outputs::ConcreteFeatureView<runir::kr::features::NumericalTag>,
    runir::kr::features::UnitContext<runir::kr::measures::outputs::Units, tyr::GroundTag>&);
template runir::kr::features::Read<runir::kr::features::BooleanTag>
runir::kr::features::read_feature<tyr::LiftedTag,
                                  runir::kr::features::BooleanTag,
                                  runir::kr::measures::outputs::Units,
                                  runir::kr::measures::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>>(
    runir::kr::measures::outputs::ConcreteFeatureView<runir::kr::features::BooleanTag>,
    runir::kr::features::UnitContext<runir::kr::measures::outputs::Units, tyr::LiftedTag>&);
template runir::kr::features::Read<runir::kr::features::NumericalTag>
runir::kr::features::read_feature<tyr::LiftedTag,
                                  runir::kr::features::NumericalTag,
                                  runir::kr::measures::outputs::Units,
                                  runir::kr::measures::outputs::ConcreteFeatureView<runir::kr::features::NumericalTag>>(
    runir::kr::measures::outputs::ConcreteFeatureView<runir::kr::features::NumericalTag>,
    runir::kr::features::UnitContext<runir::kr::measures::outputs::Units, tyr::LiftedTag>&);

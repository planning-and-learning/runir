// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The evaluation of the datalog features, instantiated once per task kind and category (the extern lists in
// runir/kr/datalog/outputs/semantics/evaluation.hpp).

#include "runir/kr/datalog/outputs/semantics/evaluation.hpp"

template runir::kr::features::Read<runir::kr::features::RelationTag>
runir::kr::features::read_feature<tyr::GroundTag,
                                  runir::kr::features::RelationTag,
                                  runir::kr::datalog::outputs::Units,
                                  runir::kr::datalog::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>>(
    runir::kr::datalog::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>,
    runir::kr::features::UnitContext<runir::kr::datalog::outputs::Units, tyr::GroundTag>&);
template runir::kr::features::Read<runir::kr::features::RelationTag>
runir::kr::features::read_feature<tyr::LiftedTag,
                                  runir::kr::features::RelationTag,
                                  runir::kr::datalog::outputs::Units,
                                  runir::kr::datalog::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>>(
    runir::kr::datalog::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>,
    runir::kr::features::UnitContext<runir::kr::datalog::outputs::Units, tyr::LiftedTag>&);

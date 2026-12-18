// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The evaluation of the atoms features, instantiated once per task kind (the extern lists in
// runir/kr/atoms/outputs/semantics/evaluation.hpp).

#include "runir/kr/atoms/outputs/semantics/evaluation.hpp"

template runir::kr::features::Read<runir::kr::features::RelationTag>
runir::kr::features::read_feature<tyr::GroundTag,
                                  runir::kr::features::RelationTag,
                                  runir::kr::atoms::outputs::Units,
                                  runir::kr::atoms::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>>(
    runir::kr::atoms::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>,
    runir::kr::features::UnitContext<runir::kr::atoms::outputs::Units, tyr::GroundTag>&);
template runir::kr::features::Read<runir::kr::features::RelationTag>
runir::kr::features::read_feature<tyr::LiftedTag,
                                  runir::kr::features::RelationTag,
                                  runir::kr::atoms::outputs::Units,
                                  runir::kr::atoms::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>>(
    runir::kr::atoms::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>,
    runir::kr::features::UnitContext<runir::kr::atoms::outputs::Units, tyr::LiftedTag>&);

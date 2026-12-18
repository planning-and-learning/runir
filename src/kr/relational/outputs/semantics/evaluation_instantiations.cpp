// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

// The evaluation of the relational features, instantiated once per task kind and category (the extern lists in
// runir/kr/relational/outputs/semantics/evaluation.hpp).

#include "runir/kr/relational/outputs/semantics/evaluation.hpp"

template runir::kr::features::Read<runir::kr::features::RelationTag>
runir::kr::features::read_feature<tyr::GroundTag,
                                  runir::kr::features::RelationTag,
                                  runir::kr::relational::outputs::Units,
                                  runir::kr::relational::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>>(
    runir::kr::relational::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>,
    runir::kr::features::UnitContext<runir::kr::relational::outputs::Units, tyr::GroundTag>&);
template runir::kr::features::Read<runir::kr::features::RelationTag>
runir::kr::features::read_feature<tyr::LiftedTag,
                                  runir::kr::features::RelationTag,
                                  runir::kr::relational::outputs::Units,
                                  runir::kr::relational::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>>(
    runir::kr::relational::outputs::ConcreteFeatureView<runir::kr::features::RelationTag>,
    runir::kr::features::UnitContext<runir::kr::relational::outputs::Units, tyr::LiftedTag>&);

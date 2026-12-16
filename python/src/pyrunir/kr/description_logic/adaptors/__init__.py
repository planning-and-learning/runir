# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

"""Description logic features: their records and expression parser."""

from pyrunir._pyrunir.kr.description_logic.adaptors import (
    ConcreteFeatureBoolean as ConcreteFeatureBoolean,
    ConcreteFeatureBooleanBuilder as ConcreteFeatureBooleanBuilder,
    ConcreteFeatureBooleanBuilderView as ConcreteFeatureBooleanBuilderView,
    ConcreteFeatureBooleanData as ConcreteFeatureBooleanData,
    ConcreteFeatureBooleanIndex as ConcreteFeatureBooleanIndex,
    ConcreteFeatureNumerical as ConcreteFeatureNumerical,
    ConcreteFeatureNumericalBuilder as ConcreteFeatureNumericalBuilder,
    ConcreteFeatureNumericalBuilderView as ConcreteFeatureNumericalBuilderView,
    ConcreteFeatureNumericalData as ConcreteFeatureNumericalData,
    ConcreteFeatureNumericalIndex as ConcreteFeatureNumericalIndex,
    ConcreteFeatureRelation as ConcreteFeatureRelation,
    ConcreteFeatureRelationBuilder as ConcreteFeatureRelationBuilder,
    ConcreteFeatureRelationBuilderView as ConcreteFeatureRelationBuilderView,
    ConcreteFeatureRelationData as ConcreteFeatureRelationData,
    ConcreteFeatureRelationIndex as ConcreteFeatureRelationIndex,
    parse_boolean as parse_boolean,
    parse_concept as parse_concept,
    parse_numerical as parse_numerical,
    parse_role as parse_role,
)

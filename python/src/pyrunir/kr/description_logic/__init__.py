# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

"""Description logic constructors, repositories and evaluation."""

from pyrunir._pyrunir.kr.description_logic import (
    Repository as Repository,
    DescriptionLogicInputConcept as DescriptionLogicInputConcept,
    DescriptionLogicInputConceptBuilder as DescriptionLogicInputConceptBuilder,
    DescriptionLogicInputConceptBuilderView as DescriptionLogicInputConceptBuilderView,
    DescriptionLogicInputConceptData as DescriptionLogicInputConceptData,
    DescriptionLogicInputConceptIndex as DescriptionLogicInputConceptIndex,
    DescriptionLogicInputRole as DescriptionLogicInputRole,
    DescriptionLogicInputRoleBuilder as DescriptionLogicInputRoleBuilder,
    DescriptionLogicInputRoleBuilderView as DescriptionLogicInputRoleBuilderView,
    DescriptionLogicInputRoleData as DescriptionLogicInputRoleData,
    DescriptionLogicInputRoleIndex as DescriptionLogicInputRoleIndex,
    InputSlotConceptIndex as InputSlotConceptIndex,
    InputSlotRoleIndex as InputSlotRoleIndex,
)
from pyrunir.kr.description_logic import (
    outputs as outputs,
    semantics as semantics,
)

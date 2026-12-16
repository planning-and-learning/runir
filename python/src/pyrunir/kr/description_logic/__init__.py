# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

"""Description logic constructors, repositories and evaluation."""

from pyrunir._pyrunir.kr.description_logic import (
    ArgumentSlotBooleanIndex as ArgumentSlotBooleanIndex,
    ArgumentSlotConceptIndex as ArgumentSlotConceptIndex,
    ArgumentSlotNumericalIndex as ArgumentSlotNumericalIndex,
    ArgumentSlotRoleIndex as ArgumentSlotRoleIndex,
    Repository as Repository,
    InputConcept as InputConcept,
    InputConceptBuilder as InputConceptBuilder,
    InputConceptBuilderView as InputConceptBuilderView,
    InputConceptData as InputConceptData,
    InputConceptIndex as InputConceptIndex,
    InputRole as InputRole,
    InputRoleBuilder as InputRoleBuilder,
    InputRoleBuilderView as InputRoleBuilderView,
    InputRoleData as InputRoleData,
    InputRoleIndex as InputRoleIndex,
    InputSlotConceptIndex as InputSlotConceptIndex,
    InputSlotRoleIndex as InputSlotRoleIndex,
    RegisterSlotConceptIndex as RegisterSlotConceptIndex,
    RegisterSlotRoleIndex as RegisterSlotRoleIndex,
)
from pyrunir.kr.description_logic import (
    adaptors as adaptors,
    cnf_grammar as cnf_grammar,
    grammar as grammar,
    semantics as semantics,
)

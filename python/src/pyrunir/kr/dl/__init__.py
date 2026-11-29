# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

"""Description logic constructors, repositories and evaluation."""

from pyrunir._pyrunir.kr.dl import (
    ArgumentBoolean as ArgumentBoolean,
    ArgumentBooleanData as ArgumentBooleanData,
    ArgumentBooleanIndex as ArgumentBooleanIndex,
    ArgumentConcept as ArgumentConcept,
    ArgumentConceptData as ArgumentConceptData,
    ArgumentConceptIndex as ArgumentConceptIndex,
    ArgumentNumerical as ArgumentNumerical,
    ArgumentNumericalData as ArgumentNumericalData,
    ArgumentNumericalIndex as ArgumentNumericalIndex,
    ArgumentRole as ArgumentRole,
    ArgumentRoleData as ArgumentRoleData,
    ArgumentRoleIndex as ArgumentRoleIndex,
    ArgumentSlotBooleanIndex as ArgumentSlotBooleanIndex,
    ArgumentSlotConceptIndex as ArgumentSlotConceptIndex,
    ArgumentSlotNumericalIndex as ArgumentSlotNumericalIndex,
    ArgumentSlotRoleIndex as ArgumentSlotRoleIndex,
    ConstructorRepository as ConstructorRepository,
    RegisterConcept as RegisterConcept,
    RegisterConceptData as RegisterConceptData,
    RegisterConceptIndex as RegisterConceptIndex,
    RegisterRole as RegisterRole,
    RegisterRoleData as RegisterRoleData,
    RegisterRoleIndex as RegisterRoleIndex,
    RegisterSlotConceptIndex as RegisterSlotConceptIndex,
    RegisterSlotRoleIndex as RegisterSlotRoleIndex,
)
from pyrunir.kr.dl import (
    cnf_grammar as cnf_grammar,
    grammar as grammar,
    semantics as semantics,
)

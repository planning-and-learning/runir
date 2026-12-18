# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

"""Knowledge representation: description logics, Datalog, features, policies and unsolvability classifiers."""

from pyyggdrasil.diagnostics import (
    ParseError as ParseError,
    SemanticError as SemanticError,
)

from pyrunir._pyrunir.kr import (
    ArityMismatchError as ArityMismatchError,
    DomainContext as DomainContext,
    DuplicateDefinitionError as DuplicateDefinitionError,
    GroundTaskContext as GroundTaskContext,
    InvalidExpressionError as InvalidExpressionError,
    LiftedTaskContext as LiftedTaskContext,
    UndefinedSymbolError as UndefinedSymbolError,
)
from pyrunir.kr import (
    arithmetic as arithmetic,
    atoms as atoms,
    classifier as classifier,
    datalog as datalog,
    description_logic as description_logic,
    features as features,
    indexicals as indexicals,
    measures as measures,
    policy as policy,
    propositional as propositional,
    relational as relational,
)

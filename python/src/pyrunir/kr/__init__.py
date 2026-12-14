# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

"""Knowledge representation: description logics, policies and unsolvability classifiers."""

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
    datalog as datalog,
    dl as dl,
    policy as policy,
    uns as uns,
)

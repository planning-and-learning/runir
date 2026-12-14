# Copyright (C) 2026 Dominik Drexler
# SPDX-License-Identifier: AGPL-3.0-only

"""Unsolvability classifiers over description logic features: their parser and factory. The features are the policy
language's (pyrunir.kr.policy.dl), in its repository."""

from pyrunir._pyrunir.kr.uns.dl import (
    ClassifierFactory as ClassifierFactory,
    parse_classifier as parse_classifier,
)

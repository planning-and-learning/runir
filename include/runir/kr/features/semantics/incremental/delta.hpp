// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_INCREMENTAL_DELTA_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_INCREMENTAL_DELTA_HPP_

namespace runir::kr::features::incremental
{

/// The change of a value from the state its producer entered before to the current one. This primary form, whether
/// the value changed, is a Boolean's and a numerical's; a category whose values are sets specializes it with the added
/// and removed members (a relation's rows; DL's concepts and roles their elements).
template<typename Category>
struct Delta
{
    bool changed = false;
};

}  // namespace runir::kr::features::incremental

#endif

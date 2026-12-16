// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/features/syntax/repository.hpp"

#include "runir/kr/arithmetic/adaptors/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/formatter.hpp"
#include "runir/kr/features/syntax/repository_instantiations.hpp"
#include "runir/kr/propositional/adaptors/syntax/feature_view.hpp"
#include "runir/kr/description_logic/declarations_instantiations.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/description_logic/semantics/formatter.hpp"
#include "runir/kr/description_logic/adaptors/syntax/feature_view.hpp"
#include "runir/kr/datalog/adaptors/syntax/program_view.hpp"
#include "runir/kr/measures/adaptors/syntax/feature_view.hpp"
#include "runir/kr/relational/adaptors/syntax/feature_view.hpp"
#include "runir/kr/indexicals/adaptors/syntax/feature_view.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include <boost/mp11.hpp>
#include <tyr/formalism/declarations_instantiations.hpp>
#include <urd/format.hpp>
#include <urd/out_of_line_instantiations.hpp>
#include <yggdrasil/formatting/cista_formatters.hpp>
#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::features::Repository, 18)
YGG_FORMALISM_BUILDER(, runir::kr::features::Builder, 18)
YGG_FORMALISM_INTERNING(, runir::kr::features::Builder, 0, 18)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::features::Builder, 0, 18)

URD_OUT_OF_LINE(runir::kr::features::Repository, 18)

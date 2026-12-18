// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/features/syntax/parser/parser_def.hpp"

namespace runir::kr::features::parser::rules
{

BOOST_SPIRIT_INSTANTIATE(identifier_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(predicate_name_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(object_name_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(quoted_predicate_name_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(quoted_object_name_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(feature_name_type<RelationTag>, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(feature_name_type<runir::kr::features::BooleanTag>, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(feature_name_type<runir::kr::features::NumericalTag>, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(numeric_reference_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(relation_expression_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(boolean_expression_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(numerical_expression_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(expression_root_type<RelationTag>, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(expression_root_type<runir::kr::features::BooleanTag>, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(expression_root_type<runir::kr::features::NumericalTag>, iterator_type, context_type)

}  // namespace runir::kr::features::parser::rules

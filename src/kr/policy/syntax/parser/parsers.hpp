// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_SRC_POLICY_SYNTAX_PARSER_PARSERS_HPP_
#define RUNIR_KR_SRC_POLICY_SYNTAX_PARSER_PARSERS_HPP_

#include "runir/kr/policy/syntax/ast/ast.hpp"

#include <boost/spirit/home/x3.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <vector>

namespace runir::kr::policy::parser
{

struct IdentifierClass;
struct QuotedStringClass;
struct SymbolSectionClass;
struct SourceMemorySectionClass;
struct TargetMemorySectionClass;
struct EntrySectionClass;
struct ActionSectionClass;
struct CalleeSectionClass;
struct ArgumentsSectionClass;
struct RegistersSectionClass;
struct FeaturesSectionClass;
struct ConditionsSectionClass;
struct EffectsSectionClass;
struct ArgumentsExpressionSectionClass;
struct RulesSectionClass;
struct MemorySectionClass;
struct ConceptArgumentClass;
struct RoleArgumentClass;
struct BooleanArgumentClass;
struct NumericalArgumentClass;
struct ArgumentClass;
struct ConceptRegisterClass;
struct RoleRegisterClass;
struct RegisterClass;
struct ConceptFeatureClass;
struct RoleFeatureClass;
struct BooleanFeatureClass;
struct NumericalFeatureClass;
struct RelationHeadFeatureClass;
struct BooleanHeadFeatureClass;
struct NumericalHeadFeatureClass;
struct QueryFeatureClass;
struct FeatureClass;
struct SymbolExpressionClass;
struct NamedValueClass;
struct PositiveConditionClass;
struct NegativeConditionClass;
struct EqualZeroConditionClass;
struct GreaterZeroConditionClass;
struct ConditionObservationClass;
struct ConditionClass;
struct PositiveEffectClass;
struct NegativeEffectClass;
struct UnchangedEffectClass;
struct IncreasesEffectClass;
struct DecreasesEffectClass;
struct EffectObservationClass;
struct EffectClass;
struct ConceptLoadRuleClass;
struct RoleLoadRuleClass;
struct ConceptChooseRuleClass;
struct RoleChooseRuleClass;
struct OrderTermClass;
struct OrderSectionClass;
struct PolicyRuleClass;
struct ControlRuleClass;
struct DoRuleClass;
struct CallRuleClass;
struct ActionRuleClass;
struct BacktrackRuleClass;
struct ArgumentObjectClass;
struct RegisterObjectClass;
struct ObjectClass;
struct XConditionClass;
struct XEffectClass;
struct CruleClass;
struct ResetPairClass;
struct RuleClass;
struct RuleEntryClass;
struct DatalogVariableClass;
struct DatalogTermClass;
struct DatalogAtomClass;
struct DatalogGoalAtomClass;
struct DatalogNegationClass;
struct DatalogNegatedGoalClass;
struct DatalogComparisonClass;
struct DatalogArithmeticClass;
struct DatalogConditionClass;
struct DatalogAggregateClass;
struct DatalogLiteralClass;
struct DatalogRuleClass;
struct DatalogHeadClass;
struct DatalogSectionClass;
struct ModuleClass;
struct ProgramClass;
struct ModuleRootClass;
struct ProgramRootClass;

using identifier_type = boost::spirit::x3::rule<IdentifierClass, ast::Identifier>;
using quoted_string_type = boost::spirit::x3::rule<QuotedStringClass, ast::Identifier>;
using symbol_section_type = boost::spirit::x3::rule<SymbolSectionClass, ast::Identifier>;
using source_memory_section_type = boost::spirit::x3::rule<SourceMemorySectionClass, ast::Identifier>;
using target_memory_section_type = boost::spirit::x3::rule<TargetMemorySectionClass, ast::Identifier>;
using entry_section_type = boost::spirit::x3::rule<EntrySectionClass, ast::Identifier>;
using action_section_type = boost::spirit::x3::rule<ActionSectionClass, ast::Identifier>;
using callee_section_type = boost::spirit::x3::rule<CalleeSectionClass, ast::Identifier>;
using concept_argument_type = boost::spirit::x3::rule<ConceptArgumentClass, ast::Argument<runir::kr::description_logic::ConceptTag>>;
using role_argument_type = boost::spirit::x3::rule<RoleArgumentClass, ast::Argument<runir::kr::description_logic::RoleTag>>;
using boolean_argument_type = boost::spirit::x3::rule<BooleanArgumentClass, ast::Argument<runir::kr::description_logic::BooleanTag>>;
using numerical_argument_type = boost::spirit::x3::rule<NumericalArgumentClass, ast::Argument<runir::kr::description_logic::NumericalTag>>;
using argument_type = boost::spirit::x3::rule<ArgumentClass, ast::ArgumentVariant>;
using arguments_section_type = boost::spirit::x3::rule<ArgumentsSectionClass, urd::Store<urd::sequence<ast::ArgumentVariant>>>;
using concept_register_type = boost::spirit::x3::rule<ConceptRegisterClass, ast::Register<runir::kr::description_logic::ConceptTag>>;
using role_register_type = boost::spirit::x3::rule<RoleRegisterClass, ast::Register<runir::kr::description_logic::RoleTag>>;
using register_type = boost::spirit::x3::rule<RegisterClass, ast::RegisterVariant>;
using registers_section_type = boost::spirit::x3::rule<RegistersSectionClass, urd::Store<urd::sequence<ast::RegisterVariant>>>;
using concept_feature_type = boost::spirit::x3::rule<ConceptFeatureClass, ast::Feature<runir::kr::description_logic::ConceptTag>>;
using role_feature_type = boost::spirit::x3::rule<RoleFeatureClass, ast::Feature<runir::kr::description_logic::RoleTag>>;
using boolean_feature_type = boost::spirit::x3::rule<BooleanFeatureClass, ast::Feature<runir::kr::description_logic::BooleanTag>>;
using numerical_feature_type = boost::spirit::x3::rule<NumericalFeatureClass, ast::Feature<runir::kr::description_logic::NumericalTag>>;
using relation_head_feature_type = boost::spirit::x3::rule<RelationHeadFeatureClass, ast::HeadFeature<runir::kr::features::RelationTag>>;
using boolean_head_feature_type = boost::spirit::x3::rule<BooleanHeadFeatureClass, ast::HeadFeature<runir::kr::description_logic::BooleanTag>>;
using numerical_head_feature_type = boost::spirit::x3::rule<NumericalHeadFeatureClass, ast::HeadFeature<runir::kr::description_logic::NumericalTag>>;
using query_feature_type = boost::spirit::x3::rule<QueryFeatureClass, ast::QueryFeature>;
using feature_type = boost::spirit::x3::rule<FeatureClass, ast::FeatureVariant>;
using features_section_type = boost::spirit::x3::rule<FeaturesSectionClass, urd::Store<urd::sequence<ast::FeatureVariant>>>;
using symbol_expression_type = boost::spirit::x3::rule<SymbolExpressionClass, ast::SymbolExpression>;
using named_value_type = boost::spirit::x3::rule<NamedValueClass, ast::NamedValue>;
using positive_condition_type = boost::spirit::x3::rule<PositiveConditionClass, runir::kr::policy::ast::Positive>;
using negative_condition_type = boost::spirit::x3::rule<NegativeConditionClass, runir::kr::policy::ast::Negative>;
using equal_zero_condition_type = boost::spirit::x3::rule<EqualZeroConditionClass, runir::kr::policy::ast::EqualZero>;
using greater_zero_condition_type = boost::spirit::x3::rule<GreaterZeroConditionClass, runir::kr::policy::ast::GreaterZero>;
using condition_observation_type = boost::spirit::x3::rule<ConditionObservationClass, runir::kr::policy::ast::ConditionObservation>;
using condition_type = boost::spirit::x3::rule<ConditionClass, ast::Condition>;
using conditions_section_type = boost::spirit::x3::rule<ConditionsSectionClass, urd::Store<urd::sequence<ast::Condition>>>;
using positive_effect_type = boost::spirit::x3::rule<PositiveEffectClass, runir::kr::policy::ast::Positive>;
using negative_effect_type = boost::spirit::x3::rule<NegativeEffectClass, runir::kr::policy::ast::Negative>;
using unchanged_effect_type = boost::spirit::x3::rule<UnchangedEffectClass, runir::kr::policy::ast::Unchanged>;
using increases_effect_type = boost::spirit::x3::rule<IncreasesEffectClass, runir::kr::policy::ast::Increases>;
using decreases_effect_type = boost::spirit::x3::rule<DecreasesEffectClass, runir::kr::policy::ast::Decreases>;
using effect_observation_type = boost::spirit::x3::rule<EffectObservationClass, runir::kr::policy::ast::EffectObservation>;
using effect_type = boost::spirit::x3::rule<EffectClass, ast::Effect>;
using effects_section_type = boost::spirit::x3::rule<EffectsSectionClass, urd::Store<urd::sequence<ast::Effect>>>;
using arguments_expression_section_type = boost::spirit::x3::rule<ArgumentsExpressionSectionClass, urd::Store<urd::sequence<ast::SymbolExpression>>>;
using concept_load_rule_type = boost::spirit::x3::rule<ConceptLoadRuleClass, ast::LoadRule<runir::kr::description_logic::ConceptTag>>;
using role_load_rule_type = boost::spirit::x3::rule<RoleLoadRuleClass, ast::LoadRule<runir::kr::description_logic::RoleTag>>;
using concept_choose_rule_type = boost::spirit::x3::rule<ConceptChooseRuleClass, ast::ChooseRule<runir::kr::description_logic::ConceptTag>>;
using role_choose_rule_type = boost::spirit::x3::rule<RoleChooseRuleClass, ast::ChooseRule<runir::kr::description_logic::RoleTag>>;
using order_term_type = boost::spirit::x3::rule<OrderTermClass, ast::OrderTerm>;
using order_section_type = boost::spirit::x3::rule<OrderSectionClass, urd::Store<urd::sequence<ast::OrderTerm>>>;
using policy_rule_type = boost::spirit::x3::rule<PolicyRuleClass, ast::PolicyRule>;
using control_rule_type = boost::spirit::x3::rule<ControlRuleClass, ast::ControlRule>;
using do_rule_type = boost::spirit::x3::rule<DoRuleClass, ast::DoRule>;
using call_rule_type = boost::spirit::x3::rule<CallRuleClass, ast::CallRule>;
using action_rule_type = boost::spirit::x3::rule<ActionRuleClass, ast::ActionRule>;
using backtrack_rule_type = boost::spirit::x3::rule<BacktrackRuleClass, ast::BacktrackRule>;
using argument_object_type = boost::spirit::x3::rule<ArgumentObjectClass, ast::ArgumentObject>;
using register_object_type = boost::spirit::x3::rule<RegisterObjectClass, ast::RegisterObject>;
using object_type = boost::spirit::x3::rule<ObjectClass, ast::Object>;
using xcondition_type = boost::spirit::x3::rule<XConditionClass, ast::XCondition>;
using xeffect_type = boost::spirit::x3::rule<XEffectClass, ast::XEffect>;
using crule_type = boost::spirit::x3::rule<CruleClass, ast::Crule>;
using reset_pair_type = boost::spirit::x3::rule<ResetPairClass, ast::ResetPair>;
using rule_type = boost::spirit::x3::rule<RuleClass, ast::Rule>;
using rule_entry_type = boost::spirit::x3::rule<RuleEntryClass, ast::RuleEntry>;
using rules_section_type = boost::spirit::x3::rule<RulesSectionClass, urd::Store<urd::sequence<ast::RuleEntry>>>;
using memory_section_type = boost::spirit::x3::rule<MemorySectionClass, urd::Store<urd::sequence<ast::NamedValue>>>;
using datalog_variable_type = boost::spirit::x3::rule<DatalogVariableClass, ast::Identifier>;
using datalog_term_type = boost::spirit::x3::rule<DatalogTermClass, ast::Identifier>;
using datalog_atom_type = boost::spirit::x3::rule<DatalogAtomClass, ast::DatalogAtom>;
using datalog_goal_atom_type = boost::spirit::x3::rule<DatalogGoalAtomClass, ast::DatalogGoalAtom>;
using datalog_negation_type = boost::spirit::x3::rule<DatalogNegationClass, ast::DatalogNegation>;
using datalog_negated_goal_type = boost::spirit::x3::rule<DatalogNegatedGoalClass, ast::DatalogNegatedGoal>;
using datalog_comparison_type = boost::spirit::x3::rule<DatalogComparisonClass, ast::DatalogComparison>;
using datalog_arithmetic_type = boost::spirit::x3::rule<DatalogArithmeticClass, ast::DatalogArithmetic>;
using datalog_condition_type = boost::spirit::x3::rule<DatalogConditionClass, ast::DatalogCondition>;
using datalog_aggregate_type = boost::spirit::x3::rule<DatalogAggregateClass, ast::DatalogAggregate>;
using datalog_literal_type = boost::spirit::x3::rule<DatalogLiteralClass, ast::DatalogLiteral>;
using datalog_rule_type = boost::spirit::x3::rule<DatalogRuleClass, ast::DatalogRule>;
using datalog_section_type = boost::spirit::x3::rule<DatalogSectionClass, urd::Store<urd::sequence<ast::DatalogRule>>>;
using datalog_head_type = boost::spirit::x3::rule<DatalogHeadClass, ast::DatalogHead>;
using module_type = boost::spirit::x3::rule<ModuleClass, ast::Module>;
using program_type = boost::spirit::x3::rule<ProgramClass, ast::Program>;
using module_root_type = boost::spirit::x3::rule<ModuleRootClass, ast::Module>;
using program_root_type = boost::spirit::x3::rule<ProgramRootClass, ast::Program>;

BOOST_SPIRIT_DECLARE(module_type, program_type, module_root_type, program_root_type)

module_root_type const& module_root_parser();
program_root_type const& program_root_parser();

}  // namespace runir::kr::policy::parser

#endif

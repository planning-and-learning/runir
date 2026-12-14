# Template dimensions

Runir separates the policy representation from the language used to express its
features. One policy language (`policy`) holds the features, conditions,
effects, rules, modules and programs, and its repository also holds the
unsolvability classifiers (`uns`). Both share one DL constructor set; each
parser rejects the constructors it does not support.

## Features and feature language

The policy records are declared in [declarations.hpp](policy/declarations.hpp),
which lists the feature categories (`FeatureCategories`) and the condition and
effect types (`ConditionTypes`, `EffectTypes`).

| Language | Representation | Named feature categories |
| --- | --- | --- |
| Policies | Module programs (`policy`) | Concept, role, Boolean, numerical, query |
| Unsolvability classifiers | DNFs over Boolean features (`uns`) | Boolean |

A classifier's Boolean features are the policy language's, in the same
repository; they may contain numerical, concept, and role expressions.

At the policy layer, the main feature types are:

```cpp
policy::Feature<FeatureTag>
policy::ConcreteFeature<FeatureTag>
```

`Feature` wraps the concrete feature. There is one feature language: its
expressions include DL constructors and relational queries.

[FeatureExpression](policy/dl/feature_data.hpp) maps a concrete feature to an expression:

| Policy `FeatureTag` | Expression type in `kr::dl` |
| --- | --- |
| `kr::dl::ConceptTag` | `Constructor<ConceptTag>` |
| `kr::dl::RoleTag` | `Constructor<RoleTag>` |
| `kr::dl::BooleanTag` | `Constructor<BooleanTag>` |
| `kr::dl::NumericalTag` | `Constructor<NumericalTag>` |
| `policy::dl::QueryFeature` | `Query<>` |

DL feature categories and valid condition/effect observation pairs have explicit
concepts; the storage context `C` of a view remains generic.

## Category and constructor

[declarations.hpp](dl/declarations.hpp) lists the constructor tags of each
category: atomic state/goal expressions, concept and role operations, Boolean
nonemptiness, numerical count and distance, concept/role registers, typed call
arguments, numerical constants and arithmetic, and Boolean constants, logic and
comparisons.

| Language | Registers | Call arguments |
| --- | --- | --- |
| Module programs (`policy`) | yes | yes |
| Unsolvability classifiers (`uns`) | no | no |

Every language accepts the other constructors. A rejected constructor is a parse
error at its source position.

The four denotation categories are `ConceptTag`, `RoleTag`, `BooleanTag`, and
`NumericalTag`. `Concept<Family, Tag>`, `Role<Family, Tag>`, `Boolean<Family, Tag>`,
and `Numerical<Family, Tag>` identify concrete operators of a family: the semantic
constructors (`SemanticFamily`), grammars (`grammar::GrammarFamily`) and CNF grammars
(`cnf_grammar::CnfGrammarFamily`). A family names its constructor tags and how its
records store operands. `Constructor<Category>` wraps the semantic alternatives for a
category. The `*ConstructorTag` concepts check membership in the corresponding
list.

`Query<Tag>` represents a relational operator, and `Query<>` wraps the query
alternatives. A query evaluates to a relation, not a fifth DL denotation
category. Queries can embed DL expressions; query projections produce concepts
or roles. `ConceptOrRoleTag` restricts projection and register types to these
two categories.

The `dl::grammar` and `dl::cnf_grammar` namespaces represent generation grammars,
separately from evaluable expressions. They contain the `Base*ConstructorTags`
only: no registers, arguments, arithmetic, Boolean operators, relational queries,
or projections; the grammar parser rejects these. `cnf_grammar::generate` writes
the generated constructors into the DL repository.

## Evaluation and storage

```cpp
// Type composition for a lifted policy numerical feature.
namespace kr = runir::kr;

using Feature = kr::policy::ConcreteFeature<kr::dl::NumericalTag>;
using StateContext = kr::dl::semantics::StateEvaluationContext<tyr::LiftedTag>;
using TransitionContext = kr::policy::dl::TransitionEvaluationContext<tyr::LiftedTag>;
```

[TransitionEvaluationContext](policy/dl/transition_evaluation_context.hpp) contains
source and target state contexts borrowing separate caches. A state context can
carry register values and call arguments; evaluating a register or argument
expression without them throws. The histories of indexical modules belong to policy
execution, not to the DL context.

The [policy repository](policy/repository.hpp) refers to a DL repository; a
[DomainContext](domain_context.hpp) holds one policy repository over the
domain's DL repository.

The index/data/view pattern is a separate representation choice:

- `urd::index<T>` is a typed handle to an interned object (`ygg::handle_t<T>` for records with a handle of
  their own: a row's is `urd::key<F, ygg::Row<F>>`, its relation's index and its row's there).
- `urd::data<T>` is its stored record.
- `urd::index_view<T, C>` combines the handle with a repository context.

The view parameter `C` identifies the storage context; it is not a feature-language
dimension.

## Other tag parameters

| Parameter | Purpose |
| --- | --- |
| `tyr::TaskKind Kind` | Selects ground or lifted planning (`GroundTag`, `LiftedTag`). |
| `tyr::formalism::FactKind` | Selects static, fluent, or derived facts for atomic state/goal constructors. Compound-expression staticness is tracked by `is_static()`, not by a separate template family. |
| `ObservationTag` | Selects Boolean or numerical conditions/effects, such as `Positive`, `EqualZero`, or `Decreases`. Valid pairs depend on the feature category and condition/effect inventory. |
| Rule tag | Selects a concrete rule body (`policy::Rule<Kind>`). |

Use the weakest constraint required by the implementation: the repository's
inventory does not define every valid generic instantiation.

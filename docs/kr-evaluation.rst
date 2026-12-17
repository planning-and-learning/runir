KR evaluation storage and rule evaluators
=========================================

Every DL expression is evaluated with ``evaluate<Kind>(expression, context)`` in C++ or
``semantics.evaluate(expression, context)`` in Python, and a policy feature with ``evaluate<Kind>(feature, context)``.
The caller names the task kind (``tyr::GroundTag`` or ``tyr::LiftedTag``); the context selects the memoization.

Evaluation interns nothing. A concept's or a role's denotation is a Yggdrasil free relation of arity 1 or 2 whose rows
are object indices, held in a scratch relation the evaluation owns and read as a ``ygg::FreeRelationBuilderView``: the
same representation as a query's or a Datalog head's rows. ``semantics/relations.hpp`` reads and writes them by their
members (``contains``, ``for_each_member``, ``for_each_successor``, ``count_successors``, ``insert``). A Boolean
feature evaluates to a ``bool``, a numerical one to a number.

Whoever keeps a value beyond an evaluation interns it in the task's ``features::ValueRepository``
(``features/semantics/value_repository.hpp``), a Yggdrasil free relation repository (Python: a pyyggdrasil
``RelationRepository``). It holds the relations of relation arguments and histories (``RelationIdentifier``;
``intern_relation_value`` in ``features/semantics/relations.hpp``) and a module's rows (``features::ValueRow``):

- registers: per register a bound flag, then its objects; a register's identifier is its flag's column;
- call arguments: the relation arguments (relation identifiers), then the Boolean, then the numerical ones, each in
  declaration order; an argument's identifier is its column;
- a call's effect values: one column per effect.

The ``features::ValueBuilder`` (``features/semantics/value_builder.hpp``) owns the pooled row builders and the scratch
relations a relation is filled in before it is interned.

Incremental evaluation
----------------------

``incremental::EvaluationGraph`` interns the features' expressions into nodes in topological order.
Each node holds its denotation in a scratch relation and its change as the rows it gained and lost
(``features::incremental::Delta<features::RelationTag>``, the change every language reports for a relation).
``incremental::IncrementalEvaluation`` schedules them over the states of a ``features::EvaluationState``, the
bookkeeping every language shares (an epoch per state, ``advance()`` per state, ``invalidate()`` per invocation):

- ``enter(context, delta)`` evaluates in the current state, reached from the previous one by ``delta`` (``nullptr``:
  unknown). It returns a ``StateEvaluation`` handle, which evaluates nodes on demand.
- Each node carries a ``features::Stamp``. A demanded node is updated from the delta if it was evaluated in the
  previous state (``consecutive``) and its children hold exact deltas. Otherwise it is initialized from the state.
- ``DeltaEvaluationPolicy`` computes the delta from the state entered in the previous epoch to the current one, for
  source and target states each.

Storage and lifetime
--------------------

- ``DenotationCaches`` memoizes denotations in the scratch relations it owns, in a static and a dynamic partition.
- ``EvaluationStorage`` owns the caches of an evaluation and the inputs of contexts made without bound inputs. Pass it
  to the context; roots and children use its caches.

.. code:: python

   from pyrunir.kr.description_logic import semantics

   storage = semantics.EvaluationStorage()
   context = semantics.GroundStateEvaluationContext(state, storage)
   value = semantics.evaluate(expression, context)

Use ``LiftedStateEvaluationContext`` for lifted states; C++ constructors take the same arguments in the same order.
``child_context()`` returns a context over the storage's caches; it borrows the same inputs. A context over separate
root caches, ``GroundStateEvaluationContext(state, caches, intermediates)``, memoizes its roots there and their
children in the intermediate storage.

The resets differ in what they release:

.. list-table::
   :header-rows: 1

   * - Operation
     - Memo entries
   * - ``caches.reset_dynamic()``, ``storage.reset_dynamic()``
     - Clear dynamic entries and free their relations
   * - ``caches.reset_all()``, ``storage.reset_all()``
     - Clear both partitions and free their relations

- An environment's ``reset_source()`` and ``reset_target()`` apply the dynamic reset to their side. Successor
  expansion resets once per source and once per candidate target, so rules inspecting the same configuration share
  computed features. Low-level callers reset themselves when the state, registers or arguments change.
- A result view is valid until its cache entry is reset or destroyed: intern what must outlive it. Python keeps owners
  alive but does not prevent resets.
- In C++, caches and storage must outlive the contexts that borrow them.

Rule evaluators
---------------

The policy language constructs ``detail::RuleEvaluators`` for a task, its program and an execution storage, in
``successor_expander_detail.hpp``. It prepares every rule of the program once, as a plain ``PreparedRule<Tag>`` (its
view, its variant, and what it resolves: an action schema, a callee), and owns what evaluating them uses: the
execution storage, the evaluation environment and the rules' scratch. A rule's evaluation is a member overloaded on
its prepared rule: ``expand(prepared, source, planning_state, emit, stop)`` emits its results, ``matches(prepared,
source, planning_state, actions, candidate)`` checks a supplied candidate.

**Interface.** ``rule_evaluator_concepts.hpp`` constrains the callbacks: ``EmitConcept<Emit, Result>`` is a mutable
callback returning whether to continue, ``StopConcept`` one returning whether to stop. Matching takes Tyr's
``LabeledNode<Kind, State, Binding>``, so a borrowed action binding need not be published. Callbacks must not reenter
their expander or planning generator.

**Contexts.** Each evaluation reads the source's planning state, whose backing storage must stay alive. Feature evaluation, classification and
conditions take a state context, ``features::StateEvaluationContextConcept<Context, Kind>``: a ``features::StateContext``
with one context per feature language, a feature evaluating in its concrete feature's language's (DL's contexts satisfy
``description_logic::semantics::StateEvaluationContextConcept``). Effects
take a transition context, ``policy::TransitionEvaluationContextConcept<Context, Kind>``: a
``policy::TransitionEvaluationContext`` holds the source's and the target's state contexts, and a transition's
conditions read its source context. C++ calls name the kind: ``is_compatible_with<Kind>``,
``all_conditions_hold<Kind>``, ``all_effects_hold<Kind>``, ``classify<Kind>``.

**Execution storage.** The rule evaluators' storage satisfies
``ExecutionStorageConcept<Storage, Kind>``. ``StoredState`` is the returned state handle (an interned program state
view or a pooled builder handle) and ``StateView`` the borrowed view used for evaluation. A rule creates a successor
with ``storage.store(planning_state, module, memory, registers, arguments, histories, call_stack)``; the histories
after a transition within an indexical module come from ``execution_storage_detail.hpp`` (:doc:`concept-policies`). Applicability checks are in
``compatibility.hpp``, the register-binding helpers of Load and Choose and the
execution-step helpers in ``successor_expander_detail.hpp``.

**Bindings and labels.** Planning candidates use Tyr's borrowed binding enumeration, valid throughout the callback.
``successor`` returns an unlabeled planning node; its label is interned only after a rule admits the transition
(including an indexical module's history admission), and grouped rules share it. Retained steps and graph edges carry indexed
bindings. Action rules read borrowed object spans from query rows.

**Order.**

- Policy search checks Backtrack guards before emitting any ordinary outcome; a match emits only a terminal failure. Otherwise
  it keeps natural rule order, deferring Policy rules into one binding-major enumeration. Action
  applicability and effect validation are lazy, for visited tuples only. A concept rule enumerates its action's
  bindings as a Do rule does, filtered by its x-conditions.

Order and repetitions of rule occurrences are preserved. Pending Choose obligations own pooled binding lists that
survive child evaluation resets. Scratch capacity grows when a wider or deeper operation first needs it.

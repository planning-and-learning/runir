KR evaluation storage and rule evaluators
=========================================

Every DL expression is evaluated with ``evaluate<Kind>(expression, context)`` in C++ or
``semantics.evaluate(expression, context)`` in Python, and a policy feature with ``evaluate<Kind>(feature, context)``.
The caller names the task kind (``tyr::GroundTag`` or ``tyr::LiftedTag``); the context selects the result repositories
and the memoization.

All results belong to a ``DenotationRepository``. Concept, role, Boolean and numerical results are interned
denotation views. A query returns a ``QueryDenotationView``, a Yggdrasil relation view over typed Tyr object indices
whose rows are borrowed ``ObjectSpanView`` values.

``semantics/interning.hpp`` provides three conversions:

- ``insert(repository, data)`` publishes prepared records. It returns ``(view, inserted)``, the flag describing only
  the top-level record; in Python, ``view, inserted = repository.insert(data)``.
- ``assign(destination, view)`` replaces mutable values, keeping buffers and clearing the destination's old identity.
- ``copy(view, CopyContext { repository, builder })`` transfers register values or denotations into another
  repository of the same planning formalism; results of the same owner are reused. Stored relation records and
  denotations hold indices, so copying a record alone does not transfer the storage it refers to.

``urd::resolve`` (or ``context.view(index)``) reads an existing representation. Each language supplies
``prepare_for_insert``, which canonicalizes once before the raw insertion; DL constructors also prepare their schema
and staticness metadata there. ``register_values_data.hpp`` provides bounds-checked
``assign_register(data, identifier, value)`` overloads.

Incremental evaluation
----------------------

``incremental::EvaluationGraph`` interns the features' expressions into nodes in topological order.
``incremental::IncrementalEvaluation`` schedules them over a sequence of states:

- ``enter(context, delta, workspace)`` starts the state reached by ``delta``, and ``enter(context)`` starts an
  unrelated one. Both return a ``StateEvaluation`` handle, which evaluates nodes on demand.
- A demanded node is updated from the delta if it was evaluated in the previous state and its children hold exact
  deltas. Otherwise it is initialized from the state.
- ``DeltaEvaluationPolicy`` computes the deltas between successive source and target states.

Storage and lifetime
--------------------

- ``DenotationCaches`` stores memoized views and owns no results. A cache belongs to one evaluation configuration:
  do not reuse its entries with other result repositories.
- ``EvaluationStorage`` owns reusable static and dynamic result repositories and their caches. Construct it from a
  prototype denotation repository (``EvaluationStorage(prototype)``) and pass it to the context; roots and children
  use its caches and repositories. Create new storage for another planning task.
- The semantic ``Builder`` (``semantics/builder.hpp``) owns pooled builders and the evaluation workspace, and keeps
  their buffers across evaluations. ``checkout<T>(builder)`` gives cleared pooled ``Data`` with its buffers;
  ``get_data<T>()`` gives raw ``Data``, and ``builder<T>(...)`` initializes a mutable denotation or relation
  builder.

.. code:: python

   from pyrunir.kr.description_logic import semantics

   scratch = semantics.EvaluationStorage(denotation_repository)
   context = semantics.GroundStateEvaluationContext(
       state, builder, scratch, arguments, registers
   )
   value = semantics.evaluate(expression, context)

Use ``LiftedStateEvaluationContext`` for lifted states; C++ constructors take the same arguments in the same order.
Contexts for classifiers omit ``arguments`` and ``registers``, and evaluating a register or argument
expression in them throws. Arguments and registers must come from the state's planning repository, which is checked
when the context is constructed. ``for_result(is_static)`` returns a context for the current result's static or
dynamic repository, and ``child_context()`` one for the intermediate storage; both borrow the same inputs.

The resets differ in what they release:

.. list-table::
   :header-rows: 1

   * - Operation
     - Memo entries
     - Owned results
   * - ``caches.reset_dynamic()``
     - Clear dynamic entries
     - Unchanged
   * - ``caches.reset_all()``
     - Clear both partitions
     - Unchanged
   * - ``storage.reset_dynamic()``
     - Clear dynamic entries
     - Reset dynamic repositories
   * - ``storage.reset_all()``
     - Clear both partitions
     - Reset both repositories

- An environment's ``reset_source()`` and ``reset_target()`` apply the dynamic storage reset to their side. Successor
  expansion resets once per source and once per candidate target, so rules inspecting the same configuration share
  computed features. Low-level callers reset themselves when the state, registers or arguments change.
- A result view is valid until its repository is reset or destroyed. Python keeps owners alive but does not prevent
  resets. Memo-only resets invalidate no results; storage resets clear the affected memo entries first, and a full
  reset also clears the static join indexes.
- Row identities come from one process-wide counter, so cached joins never confuse rows of different repositories or
  resets.
- In C++, builders, caches and storage must outlive the contexts that borrow them; interned results depend only on
  their repositories.

Durable final results with scratch intermediates
------------------------------------------------

Module-call arguments and retained grammar results need durable roots without keeping every intermediate result. Pass
separate root caches, the durable repository and the intermediate storage:

.. code:: python

   from pyrunir.kr.description_logic import semantics

   root_memo = semantics.DenotationCaches()
   context = semantics.GroundStateEvaluationContext(
       state, builder, root_memo, denotation_repository, scratch, arguments, registers
   )
   value = semantics.evaluate(expression, context)

   root_memo.reset_dynamic()
   scratch.reset_dynamic()
   # A computed root in denotation_repository remains valid here.

Reset the root memo when its input state, registers or arguments change; that leaves the durable repository intact.
Use fresh memoization when changing result repositories. Call execution and grammar evaluation configure these
contexts themselves.

- **Argument leaves** return their interned argument views as they are, whatever output repository the context
  selects. Supply task-owned arguments when storing their indices in task-owned call bundles.
- **A query rename** interns a schema change and shares its child's canonical rows; the renamed result lives in the
  child's partition.
- **Query identity** is the ordered numeric column schema and the row set: equal schemas and rows share a result
  whatever constructor repository or insertion order produced them, and variable names stay on the expressions.
  Iteration follows interned row indices.
- **Relation storage.** ``DenotationRepository::relation_repository()`` is the Yggdrasil relation storage
  (``pyyggdrasil.formalism.RelationRepository`` in Python, with ``RelationView`` results). Clear the expression
  caches before clearing or reusing a constructor repository; interned query results own their schemas and rows and
  stay valid.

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

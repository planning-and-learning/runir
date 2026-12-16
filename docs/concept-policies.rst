Indexical concept policies
==========================

Indexical concept policies are part of the policy language (``runir::kr::policy``, ``pyrunir.kr.policy``): a module
with a ``(:reset-spo ...)`` section is *indexical*, and any module can use concept rules (``crule``). Their features,
conditions and effects are the policy language's; an indexical module adds histories of its relation features of arity 1, which
admit or reject its transitions.

Structural termination has no analysis for them: ``structural_termination`` throws ``std::invalid_argument`` (Python:
``ValueError``) for a module that is indexical or has a concept rule, and so does ``find_solution`` unless
``ProgramSearchOptions::throw_on_cycle`` is set, which instead throws when the search reaches a state on its current
path.

Rules
-----

A concept rule names an action and binds its original action parameters by position; bindings that action
normalization introduces are excluded. For example, a Gripper rule can pick up a ball:

.. code:: lisp

   (:rule (:symbol pick) (:expression
     (:source-memory m0) (:target-memory m0)
     (:crule (:action "pick") (:arguments ball room gripper)
       (:conditions)
       (:xconditions
         (not-belongs (:argument ball) (:relation carried)))
       (:xeffects
         (enter (:argument ball) (:relation carried)))
       (:effects (increases carried_count)))))

Here ``carried`` is a relation feature of arity 1 (a concept) and ``carried_count`` a numerical feature.

- ``belongs`` and ``not-belongs`` test membership in the source configuration; ``enter`` and ``exit`` test a change
  of membership across the transition.
- A subject can also be a loaded register of arity 1: ``(belongs (:register selected) (:relation carried))``.
  Every direct indexical test on an unset register is false, including ``not-belongs``; inside DL expressions an
  unset register denotes the empty set.
- On each admitted concept-rule transition at least one original action argument must enter a declared concept, also
  when ``:xeffects`` is empty.

A module declares its registers and call arguments by category, a relation one with its arity:
``(:registers (:relation selected 1))`` and ``(:arguments (:relation X 1) (:boolean b) (:numerical n))``. Features
read them as ``(register selected)`` and ``(argument X)``. A register holds one tuple of its arity or none (unset);
read as a feature, it is a relation with at most one tuple. A register of arity 0 holds the empty tuple or nothing. A
call passes as many arguments of each category as its callee declares, relations of the same arities.

A Load branches over the tuples of a relation feature and assigns the chosen tuple to a register of the feature's
arity. It can constrain the resulting feature change:

.. code:: lisp

   (:load (:conditions) (:relation candidates)
     (:register selected)
     (:effects (increases selected_count)))

Load effects compare the source and target
register assignments in the same planning state; concept-rule effects compare the source and target planning states
with unchanged registers. Missing or empty ``:effects`` constrain nothing. A Load from an empty denotation has no
successor, as everywhere in the policy language; rejected action candidates contribute no successor either.

Histories and resets
--------------------

In an indexical module each relation feature of arity 1 has a history, initially empty, of the objects that entered
it.

1. For a candidate transition within the module (a Load, Choose, Policy, Do, Action or concept rule), compute the
   objects that newly enter each such feature, from the planning state and the register assignment. Reject the
   transition if one of them is already in that feature's source history.
2. After admission, add the entries to the histories, then apply the resets.

A module's rules may be followed by ``(:reset-spo ...)``, which may be empty and makes the module indexical.
``(:prec C D)`` means that any change to ``D``, an entry or an exit, clears ``C``'s history. Precedence is transitive
and must be acyclic. A reset overrides the history additions of the same transition, but cannot make a forbidden
re-entry admissible, because admission checks the source histories.

Histories belong to a module activation, like its registers: a Control rule keeps them (it changes no feature), a
call starts the callee with empty histories, and a return restores the caller's. A module that is not indexical has
none, and its concept rules require no progress. Memory, registers, histories and the planning state all belong to a
program state's identity, so two states with the same planning state can have different legal successors.

Python execution
----------------

.. code:: python

   from pyrunir.kr import policy

   program = policy.parse_program(
       description, planning_domain, task_context.domain_context.policy_repository
   )
   options = policy.GroundProgramSearchOptions()
   options.throw_on_cycle = True
   result = policy.find_ground_solution(task_context, program, options)

Use the ``Lifted`` options and ``find_lifted_solution`` for lifted tasks. Search is the policy language's
(:doc:`proof-search`): ``universal=False`` returns a plan on success, Load transitions contributing no planning
actions; ``universal=True`` explores every reachable outcome and reports a proof graph, dead ends and open states.
Goals terminate before any rule is applied, and time and state limits bound both modes.

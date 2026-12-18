Atoms
=====

The atoms of a predicate in the state or in the goal, as a relation. Datalog, relational expressions and description
logic read the state only through them, as inputs.

Syntax
------

- Records: ``Atom<AtomicStateTag<K>>`` and ``Atom<AtomicGoalTag<K>>`` for ``K`` in static, fluent and derived.
- Repository: ``runir::kr::atoms::Repository``.

An atoms expression is written wherever a relation operand is (a relational ``q_input``, a concept or role operand);
Datalog builds one where a rule body names a predicate. Its
columns are named by position ``x1 … xk``, as at every feature boundary (``features::relation_columns``).

.. list-table::
   :header-rows: 1
   :widths: 45 55

   * - Syntax
     - Semantics
   * - ``(q_atomic_state "p")``
     - the atoms of ``p`` in the state
   * - ``(q_atomic_goal "p" true|false)``
     - the atoms of ``p`` in the goal's positive or negative literals

Inputs
------

None: an atoms feature reads the state and the goal.

Outputs
-------

``runir::kr::atoms::outputs::ConcreteFeature<C>`` for ``C`` in ``Categories``: ``RelationTag``.

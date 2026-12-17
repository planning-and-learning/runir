Relational expressions
======================

Queries over relations: the relational algebra as a feature language.

Syntax
------

- Records: ``Query<Tag>``, one tag per operator; ``QueryColumn``.
- Repository: ``runir::kr::relational::Repository``.

Parsed by ``runir::kr::relational::parser``. ``Q`` are queries, ``(x …)`` column names, ``F`` a feature, ``s`` the state, ``g`` the goal.

.. list-table::
   :header-rows: 1
   :widths: 45 55

   * - Syntax
     - Semantics
   * - ``(q_atomic_state "p" (x1 … xk))``
     - the atoms of ``p`` in ``s``, columns ``x1 … xk``
   * - ``(q_atomic_goal "p" true|false (x1 … xk))``
     - the positive (true) or negative (false) goal atoms of ``p``
   * - ``(q_input (x1 … xk) F)``
     - the value of ``F``, columns ``x1 … xk``
   * - ``(q_join Q1 Q2)``
     - ``Q1 ⋈ Q2``, the natural join
   * - ``(q_project (x …) Q)``
     - ``π_{x …}(Q)``
   * - ``(q_rename (y …) Q)``
     - ``Q`` with its columns renamed to ``y …``, in order
   * - ``(q_select_equal x y Q)``
     - ``σ_{x = y}(Q)``
   * - ``(q_select_value x "o" Q)``
     - ``σ_{x = o}(Q)``
   * - ``(q_union Q1 Q2)``
     - ``Q1 ∪ Q2``
   * - ``(q_difference Q1 Q2)``
     - ``Q1 \ Q2``
   * - ``(q_generic_join (v …) (x …) Q1 … Qn)``
     - ``Q1 ⋈ … ⋈ Qn`` by variable order ``v …``, projected to ``x …``
   * - ``(q_empty (x …))``
     - the empty relation over ``x …``

Inputs
------

``Input<C>`` for ``C`` in ``RelationTag``, ``BooleanTag``, ``NumericalTag``. Relational is the one language that writes
its inputs (``q_input``): its operators match columns by name, so a bound feature's columns must be named; a Boolean or
a number is a nullary or unary relation.

Outputs
-------

``runir::kr::relational::outputs::ConcreteFeature<C>`` for ``C`` in ``Categories``: ``RelationTag`` (a query, of its arity).

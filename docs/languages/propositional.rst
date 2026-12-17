Propositional
=============

Nullary atoms, Boolean constants and connectives.

Syntax
------

- Records: ``Atom<Tag>`` (state or goal), ``Constant``, ``Not``, ``BinaryOperator<LogicalOperatorKind>``,
  ``BinaryOperator<ComparisonOperatorKind>``.
- Repository: ``runir::kr::propositional::Repository``.

Parsed by ``runir::kr::propositional::parser``. ``P``, ``Q`` are Boolean features or expressions, ``s`` the state, ``g`` the goal.
A state atom takes no polarity, as in every language (``(b_not P)`` negates); a goal atom keeps it: the goal has positive
and negative atoms. ``b_eq`` and ``b_neq`` over Boolean operands are this language's; over numbers, arithmetic's.

.. list-table::
   :header-rows: 1
   :widths: 45 55

   * - Syntax
     - Semantics
   * - ``(b_atomic_state "p")``
     - whether ``p`` holds in ``s``
   * - ``(b_atomic_goal "p" true|false)``
     - whether ``g`` has a positive (true) or negative (false) atom of ``p``
   * - ``(b_const true|false)``
     - the constant
   * - ``(b_and P Q)``
     - ``P ∧ Q``
   * - ``(b_or P Q)``
     - ``P ∨ Q``
   * - ``(b_not P)``
     - ``¬P``
   * - ``(b_eq P Q)``
     - ``P ↔ Q``
   * - ``(b_neq P Q)``
     - ``P ⊕ Q``

Inputs
------

``Input<C>`` for ``C`` in ``BooleanTag``.

Outputs
-------

``runir::kr::propositional::outputs::ConcreteFeature<C>`` for ``C`` in ``Categories``: ``BooleanTag``.

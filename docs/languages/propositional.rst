Propositional
=============

Boolean constants and connectives.

Syntax
------

- Records: ``Constant``, ``Not``, ``BinaryOperator<LogicalOperatorKind>``,
  ``BinaryOperator<ComparisonOperatorKind>``.
- Repository: ``runir::kr::propositional::Repository``.

Parsed by ``runir::kr::propositional::parser``. ``P``, ``Q`` are Boolean features or expressions. Whether a nullary atom
holds is a measure of an atoms feature (:doc:`atoms`): ``(b_nonempty (q_atomic_state "p"))``. ``b_eq`` and ``b_neq``
over Boolean operands are this language's; over numbers, arithmetic's.

.. list-table::
   :header-rows: 1
   :widths: 45 55

   * - Syntax
     - Semantics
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

Arithmetic
==========

Numerical constants, operators and comparisons.

Syntax
------

- Records: ``Constant``, ``BinaryOperator<ArithmeticOperatorKind>``, ``BinaryOperator<ComparisonOperatorKind>``.
- Repository: ``runir::kr::arithmetic::Repository``.

Parsed by ``runir::kr::arithmetic::parser``. ``a``, ``b`` are numerical features or expressions; values are natural
numbers with ∞.
A comparison yields a Boolean, so it takes the ``b_`` prefix; with numerical operands it is an arithmetic record, with
Boolean operands a propositional one (the parser chooses by the operands' category).

.. list-table::
   :header-rows: 1
   :widths: 45 55

   * - Syntax
     - Semantics
   * - ``(n_const n)``
     - ``n``
   * - ``(n_add a b)``
     - ``a + b`` (∞ on overflow)
   * - ``(n_sub a b)``
     - ``max(a − b, 0)``
   * - ``(n_mul a b)``
     - ``a · b`` (∞ on overflow)
   * - ``(n_div a b)``
     - ``⌊a / b⌋`` (∞ if ``b = 0``)
   * - ``(n_min a b)``
     - ``min(a, b)``
   * - ``(n_max a b)``
     - ``max(a, b)``
   * - ``(b_eq a b)``
     - ``a = b``
   * - ``(b_neq a b)``
     - ``a ≠ b``
   * - ``(b_lt a b)``
     - ``a < b``
   * - ``(b_le a b)``
     - ``a ≤ b``
   * - ``(b_gt a b)``
     - ``a > b``
   * - ``(b_ge a b)``
     - ``a ≥ b``

Inputs
------

``Input<C>`` for ``C`` in ``NumericalTag``.

Outputs
-------

``runir::kr::arithmetic::outputs::ConcreteFeature<C>`` for ``C`` in ``Categories``: ``NumericalTag``, ``BooleanTag`` (a
comparison).

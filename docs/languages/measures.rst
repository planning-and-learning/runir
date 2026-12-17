Measures
========

Measures of a relation: whether it is nonempty, its size and its least value. They are the only way a relation
becomes a Boolean or a number.

Syntax
------

- Records: ``Measure<Tag>`` for ``NonemptyTag``, ``CountTag`` and ``MinTag``.
- Repository: ``runir::kr::measures::Repository``.

Parsed by ``runir::kr::measures::parser``. ``R`` is a relation feature or expression, ``x`` one of its columns.

.. list-table::
   :header-rows: 1
   :widths: 45 55

   * - Syntax
     - Semantics
   * - ``(b_nonempty R)``
     - ``R ≠ ∅``
   * - ``(n_count R)``
     - ``|R|``
   * - ``(n_min x R)``
     - ``γ_{min(x)}(R)``: the least value in column ``x`` of ``R`` (∞ if ``R = ∅``)

Inputs
------

``Input<C>`` for ``C`` in ``RelationTag``.

Outputs
-------

``runir::kr::measures::outputs::ConcreteFeature<C>`` for ``C`` in ``Categories``: ``BooleanTag``, ``NumericalTag``.

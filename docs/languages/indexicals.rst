Indexicals
==========

The values a module reads in its activation: its registers and its call arguments.

Syntax
------

- Records: ``Register`` (its arity), ``Argument<C>``.
- Repository: ``runir::kr::indexicals::Repository``.

Parsed by ``runir::kr::indexicals::parser``. ``r`` is a register's, ``x`` an argument's name or position. Both are
references to declared names, so they take the colon form (:ref:`surface-syntax`), as rules write ``(:register r)``.

.. list-table::
   :header-rows: 1
   :widths: 45 55

   * - Syntax
     - Semantics
   * - ``(:register r)``
     - the tuple bound to ``r``: a relation of ``r``'s arity with one row, or none while unbound
   * - ``(:argument x)``
     - the value of call argument ``x``: a relation, a Boolean or a number

Inputs
------

None: an indexical reads its activation, not other features.

Outputs
-------

``runir::kr::indexicals::outputs::ConcreteFeature<C>`` for ``C`` in ``Categories``: ``BooleanTag``, ``NumericalTag``,
``RelationTag``.

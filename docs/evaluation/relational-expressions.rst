Relational expressions
======================

Relational expressions evaluates its features as described in :doc:`full-and-delta`.

Unit
----

Key: a query; the unit is its plan, whose leaves are its inputs (the state's atoms among them, as atoms
features). Equal queries share a unit.

Initialize
----------

Evaluates the plan from its leaves' rows.

Update
------

Updates the plan from its leaves' added and removed rows (:doc:`/relational/incremental-relations`).

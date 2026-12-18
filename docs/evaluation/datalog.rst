Datalog
=======

Datalog evaluates its features as described in :doc:`full-and-delta`.

Unit
----

Key: a program; its heads share the unit. It reads its inputs' rows (a predicate in a rule body is an
atoms feature, :doc:`atoms`).

Initialize
----------

Evaluates the program from its inputs' rows.

Update
------

Updates the program from its inputs' added and removed rows.

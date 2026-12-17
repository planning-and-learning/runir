Datalog
=======

Datalog evaluates its features as described in :doc:`full-and-delta`.

Unit
----

Key: a program; its heads share the unit. It reads the state's atoms and its inputs' rows.

Initialize
----------

Evaluates the program from the state's atoms and its inputs' rows.

Update
------

Updates the program from the state's atom changes (``context.changes()``) and its inputs' added and removed
rows.

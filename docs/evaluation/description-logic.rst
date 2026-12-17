Description logic
=================

Description logic evaluates its features as described in :doc:`full-and-delta`.

Unit
----

Key: a constructor; equal subexpressions share a unit. Its operands are other keys, read through
``context.read(key)``.

Initialize
----------

Computes the denotation from the state and from its operands' denotations.

Update
------

Applies its operands' changes and the state's atom changes (``context.changes()``) by the constructor's update rule.

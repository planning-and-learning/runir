Categories and values
=====================

Every feature has a category, and every category its value and its change.

Categories
----------

.. list-table::
   :header-rows: 1

   * - Category
     - Value (``Value<C>``)
     - Change (``incremental::Delta<C>``)
   * - ``BooleanTag``
     - ``bool``
     - whether the value changed
   * - ``NumericalTag``
     - ``ygg::uint_t``
     - whether the value changed
   * - ``RelationTag``
     - a relation of object tuples
     - the rows added and the rows removed

Values
------

A relation's value is a view: of a relation interned in the value repository, or of a scratch relation its language
evaluated it into. Evaluation does not intern: a caller interns only what it chooses to keep.

Value repository
----------------

``features::ValueRepository`` holds the relations and rows of values a caller chooses to keep (a history in a search
node). Registers and call arguments are scratch rows of the scope, not interned.

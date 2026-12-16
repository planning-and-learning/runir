Integration notes
=================

Python serialization
--------------------

``pyyggdrasil.serialization.Dictionaries`` provides structured native representations of every library's types, in one
shared registry. Callers select the entity types to deduplicate and assign table names and reference prefixes.

Search, execution, and validation use the native APIs directly. Downstream applications combine the representations and
choose how to render and save them. Output documentation lives under each repository's ``docs/serialization/``
directory.

Feature-generation grammars
---------------------------

Generation grammars cover a subset of the feature language: concepts, roles and Boolean atoms. Relational queries,
``c_project`` and ``r_project`` are supported in concrete features, but are rejected in generation grammars.
``b_nonempty`` and ``n_count`` are measures, not DL constructors, so generation grammars reject them and have no
numerical non-terminals. The grammar parser reports these restrictions explicitly.

Table rendering
---------------

``pyyggdrasil.serialization.table.render_table`` adapts serialized rows to ``tabulate``, encoding nested JSON cells
compactly and optionally adding dictionary references. ``tabulate`` provides the layouts and scalar formatting.
Applications choose their columns and files.

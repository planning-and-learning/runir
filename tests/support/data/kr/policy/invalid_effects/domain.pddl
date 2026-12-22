; `step` applies to every object, but its numeric effects conflict for one that clashes: that binding has no successor.
(define (domain invalid-effects)
  (:requirements :strips :numeric-fluents :conditional-effects)
  (:predicates (clash ?x) (done ?x))
  (:functions (level))
  (:action step
    :parameters (?x)
    :precondition (and)
    :effect (and (done ?x)
                 (when (clash ?x) (assign (level) 1))
                 (when (clash ?x) (assign (level) 2)))))

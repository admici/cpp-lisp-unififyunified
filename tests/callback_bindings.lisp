(defun discard (tab group) '(table))
(unifier sample discard)
(unify (table (X 1)) ((sample a) (sample b)))
(unify (table (X 1)) ((sample a) (sample b)) (X 2))

(defun resolve-nested (tab group) '(table (X (list 5)) (Y 5)))
(unifier sample resolve-nested)
(unify (table (X (list Y))) ((sample a) (sample b)))
(unify (table (X (list 4))) ((sample a) (sample b)))

(defun discard-y (tab group) '(table (X (list 5))))
(unifier sample discard-y)
(unify (table (X (list Y)) (Y 5)) ((sample a) (sample b)))

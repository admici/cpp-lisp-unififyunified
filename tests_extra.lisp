(unify (table (X Y) (Y Z)) (X (list 1 2)))

(unify (table (X X)) (X 3))

(unify (table (X Y) (Y X)) (X 3))

(unify (table (X (list Y)) (Y X)))

(unify (table (Y X)) (X (list Y)))

(unify (table (X 1) (X 1)) (X 1))

(unify (table) ((list) (list)))

(unify (table) ((associative-commutative-list) (associative-commutative-list)))

(unify (table) ((associative-commutative-list X Y Z) (associative-commutative-list 1 2 3)) (X 3) (Y 1))

(unify (table) ((list (associative-commutative-list X Y) 5) (list (associative-commutative-list 1 2) 5)) (Y 1))

(unify (table) ((associative-commutative-list X X X) (associative-commutative-list 1 2 3)))

(unify (table) ((associative-commutative-list X) (associative-commutative-list 1 2)))

(unify (table) (X "\x41\101\t"))

(defun rev (xs acc) (if (null xs) acc (rev (cdr xs) (cons (car xs) acc))))
(rev '(1 2 3) '())

(defun rev (xs acc) acc)
(rev '(1 2 3) '())

(defun accept (tab g) tab)
(unifier custom accept)
(unify (table) ((custom 1) (custom 2)))
(defun reject (tab g) 'no)
(unifier custom reject)
(unify (table) ((custom 1) (custom 2)))

(unify (table) (X (u 1)))
(unify (table) (X X (u 1)))
(unify (table) (X (u 1)) (X X))
(unify (table) ((u 1) (u 1)))
(unify (table (A X) (B X)) (A B Y))
(unify (table (A X) (B X)) (A B (u 1)))
(unify (table) ())
(unify (table) (X ()))
(unify (table (K list)) ((K 1) (list 1)))
(unify (table) (a "a"))
(unify (table) (01 1))
(unify (table) '(car car))
(unify (table) ((associative-commutative-list (associative-commutative-list a b) c) (associative-commutative-list a (associative-commutative-list b c))))
(unify (table) (X (list Y)) (Y 5))
; Сохранение исходных связей и проверка циклов
(defun discard (tab g) '(table))
(unifier bad discard)
(unify (table (X 1)) ((bad a) (bad b)) (X 2))
(defun rewrite (tab g) '(table (X (list 5)) (Y 5)))
(unifier bad rewrite)
(unify (table (X (list Y))) ((bad a) (bad b)))
(unify (table (X (list 4))) ((bad a) (bad b)))
(defun cyclic (tab g) '(table (X Y) (Y X)))
(unifier bad cyclic)

(unify (table) ((bad a) (bad b)))
(unifier point list-unifier)
(unify (table) ((point X 2) (point 1 Y)))
(unifier bag ac-list-unifier)
(unify (table) ((bag X 1) (bag 1 2)))
(defun local (tab g) (unify tab '((bag X Y) (bag 1 2))))
(unifier demo local)
(unify (table) ((demo a) (demo b)) (X 2))

(unify (table) ((bag X Y) (bag 1 2)) (X 2))
(defun keys (g) (if (null g) '() (cons (car (cdr (car g))) (keys (cdr g)))))
(defun key-rule (tab g) (unify tab (keys g)))
(unifier record key-rule)
(unify (table) ((record X a) (record 3 b)))
(unify (table) ((record 1 a) (record 3 b)))
(unify (table) ((record X a) (record Y b) (record 3 c)))
(unifier atom key-rule)
(unifier record keys)
(unify (table) (X Y) (Y (list X)))

(unify (table (A X) (B X)) (X (u 1)) (A B))
(unify (table (X (foo a)) (Y X)) (X Y))
(unify (table (A (u 1)) (B (u 1))) (A B))
(unify (table (A B) (B C) (D C)) (A D 5))
(unify (table (A X) (B X)) (A B (list A)))

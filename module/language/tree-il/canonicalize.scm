;;; Canonicalization of Tree-IL for better constant folding
;;;
;;; Copyright (C) 2026 Olivier Dion <olivier.dion at polymtl dot ca>
;;;
;;; This library is free software: you can redistribute it and/or modify
;;; it under the terms of the GNU Lesser General Public License as
;;; published by the Free Software Foundation, either version 3 of the
;;; License, or (at your option) any later version.
;;;
;;; This library is distributed in the hope that it will be useful, but
;;; WITHOUT ANY WARRANTY; without even the implied warranty of
;;; MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
;;; Lesser General Public License for more details.
;;;
;;; You should have received a copy of the GNU Lesser General Public
;;; License along with this program.  If not, see
;;; <http://www.gnu.org/licenses/>.

;;; Commentary:
;;;
;;; This pass canonicalizes Tree-IL expressions to enable better constant
;;; folding.  For associative and commutative primitives, it:
;;;
;;;   1. Flattens nested calls:
;;;     (+ (+ x 1) y 2) => (+ x 1 y 2)
;;;
;;;   2. Reorders constants first:
;;;     (+ x 1 y 2) => (+ 1 2 x y)
;;;
;;;   3. Rebuilds as left-associative tree:
;;;     (+ (+ (+ 1 2) x) y)
;;;
;;; After constants folding, this yields:
;;;
;;;   (+ (+ (+ 1 2) x) y) => (+ (+ 3 x) y)
;;;
;;; Code:

(define-module (language tree-il canonicalize)
  #:use-module (ice-9 match)
  #:use-module (language tree-il)
  #:use-module (language tree-il primitives)
  #:export (canonicalize))

;; Recursively flatten nested calls of the same primitive.
;;
;; This assumes that NAME is a primitive operation that is associative.
;;
;; e.g:
;;   (+ (+ a b) c)             -> (+ a b c)
;;   (+ (+ 1 (+ x 2)) (+ 3 y)) -> (+ 1 x 2 3 y)
(define (flatten-associative-args name args)

  (define (is-same-primitive? name*)
    (eq? name* name))

  (define (flatten args acc)
    (match args
      (() acc)
      ((($ <primcall> src (? is-same-primitive?) inner-args) . rest)
       (flatten rest (flatten inner-args acc)))
      ((arg . rest)
       (flatten rest (cons arg acc)))))

  (reverse! (flatten args '())))

;; Reorder arguments so constants come first.
;;
;; e.g.: (+ a 1 b 2) -> (+ 1 2 a b)
(define (reorder-commutative-args args)
  (let loop ((args args)
             (consts '())
             (others '()))
    (match args
      (()
       ;; Note that we could avoid the reverses on the sub-lists to
       ;; avoid keeping the arguments order, since this is only done on
       ;; commutative operations.
       (append (reverse! consts) (reverse! others)))
      (((and ($ <const>) arg) . rest)
       (loop rest (cons arg consts) others))
      ((arg . rest)
       (loop rest consts (cons arg others))))))

;; Build a left-associative tree from a list of arguments.
;;
;; e.g.: (+ a b c d) => (+ (+ (+ a b) c) d)
(define (build-left-associative-tree src name args)
  (match args
    ((x y) (make-primcall src name (list x y)))
    ((x y . rest)
     (build-left-associative-tree
      src name
      (cons (make-primcall src name (list x y)) rest)))
    (_ #f)))

(define (canonicalize-primcall src name args)
  "Return a canonicalize primcall out of SRC, NAME and ARGS, iif NAME is a
known primitives that is associative and commutative.  Otherwise, return #f."
  (cond
   ((associative+commutative-primitive? name)
    (let* ((args (flatten-associative-args name args))
           (args (reorder-commutative-args args)))
      (build-left-associative-tree src name args)))
   (else
    #f)))

(define (canonicalize exp)
  "Traverse EXP in post-order, canonicalizing sub-expressions as they are
found."
  (post-order
   (lambda (exp)
     (match exp
       (($ <primcall> src name args)
        (or (canonicalize-primcall src name args) exp))
       (_ exp)))
   exp))

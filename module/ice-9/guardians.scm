;;; Copyright (C) 2025 Free Software Foundation, Inc.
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
;;; This is an implementation of guardians as described in:
;;;
;;;  R. Kent Dybvig, Carl Bruggeman, and David Eby.  "Guardians in a
;;;  Generation-Based Garbage Collector."  PLDI 1993.
;;;  https://dl.acm.org/doi/abs/10.1145/173262.155110
;;;
;;; Our implementation is terms of Whippet's multi-priority finalizers:
;;; https://wingolog.org/archives/2024/07/22/finalizers-guardians-phantom-references-et-cetera
;;;
;;; Specifically, all guardian finalizers will run before any "normal"
;;; finalizer runs, so guarded objects that are returned to Scheme
;;; aren't finalized yet.
;;;
;;; Code:


(define-module (ice-9 guardians)
  #:use-module (system finalizers)
  #:use-module (ice-9 atomic)
  #:use-module (ice-9 match)
  #:replace (make-guardian))

(define (immediate? x)
  (cond
   ((exact-integer? x) (<= most-negative-fixnum x most-positive-fixnum))
   ((char? x)          #t)
   ((eq? x #f)         #t)
   ((eq? x #nil)       #t)
   ((eq? x '())        #t)
   ((eq? x #t)         #t)
   ((unspecified? x)   #t)
   ((eof-object? x)    #t)
   (else               #f)))

(define (heap-object? x)
  (not (immediate? x)))

(define (make-atomic-fifo)
  (define inbox (make-atomic-box '()))
  (define outbox (make-atomic-box '()))
  (define (push! x)
    (let lp ((in (atomic-box-ref inbox)))
      (let ((prev (atomic-box-compare-and-swap! inbox in (cons x in))))
        (if (eq? prev in)
            (values)
            (lp prev)))))
  (define (transfer! in out)
    (match in
      (() (values))
      ((x) x)
      ((x . in*)
       (let* ((out* (cons x out))
              (out** (atomic-box-compare-and-swap! outbox out out*)))
         (if (eq? out out**)
             (transfer! in* out*)
             (transfer! in out**))))))
  (define (pop!)
    (let lp ((out (atomic-box-ref outbox)))
      (match out
        ((head . tail)
         (let ((prev (atomic-box-compare-and-swap! outbox out tail)))
           (if (eq? prev out)
               head
               (lp prev))))
        (()
         (match (atomic-box-swap! inbox '())
           (() #f)
           (in
            (transfer! in '())))))))
  (values push! pop!))

(define (make-guardian)
  "Create a new guardian.  A guardian protects a set of objects from
garbage collection, allowing a program to apply cleanup or other
actions.

@code{make-guardian} returns a procedure representing the guardian.
Calling the guardian procedure with an argument adds the argument to
the guardian's set of protected objects.  Calling the guardian
procedure without an argument returns one of the protected objects
which are ready for garbage collection, or @code{#f} if no such object
is available.  Objects which are returned in this way are removed from
the guardian.

You can put a single object into a guardian more than once and you can
put a single object into more than one guardian.  The object will then
be returned multiple times by the guardian procedures.

An object is eligible to be returned from a guardian when it is no
longer referenced from outside any guardian.

There is no guarantee about the order in which objects are returned
from a guardian.  If you want to impose an order on finalization
actions, for example, you can do that by keeping objects alive in some
global data structure until they are no longer needed for finalizing
other objects.

Being an element in a weak vector, a key in a hash table with weak
keys, or a value in a hash table with weak value does not prevent an
object from being returned by a guardian.  But as long as an object
can be returned from a guardian it will not be removed from such a
weak vector or hash table.  In other words, a weak link does not
prevent an object from being considered collectable, but being inside
a guardian prevents a weak link from being broken.

A key in a weak key hash table can be though of as having a strong
reference to its associated value as long as the key is accessible.
Consequently, when the key only accessible from within a guardian, the
reference from the key to the value is also considered to be coming
from within a guardian.  Thus, if there is no other reference to the
value, it is eligible to be returned from a guardian."
  (define-values (push! pop!) (make-atomic-fifo))
  (define (guard! obj)
    (when (heap-object? obj)
      (add-finalizer! obj push! %guardian-finalizer-priority)))
  (define guardian
    (case-lambda
     (()
      (pop!))
     ((obj)
      (guard! obj)
      (values))))
  guardian)

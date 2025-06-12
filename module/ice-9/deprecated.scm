;;;; Copyright (C) 2025 Free Software Foundation, Inc.
;;;;
;;;; This library is free software; you can redistribute it and/or
;;;; modify it under the terms of the GNU Lesser General Public
;;;; License as published by the Free Software Foundation; either
;;;; version 3 of the License, or (at your option) any later version.
;;;; 
;;;; This library is distributed in the hope that it will be useful,
;;;; but WITHOUT ANY WARRANTY; without even the implied warranty of
;;;; MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
;;;; Lesser General Public License for more details.
;;;; 
;;;; You should have received a copy of the GNU Lesser General Public
;;;; License along with this library; if not, write to the Free Software
;;;; Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
;;;;

(define-module (ice-9 deprecated)
  #:use-module (ice-9 guardians)
  #:use-module (ice-9 object-properties)
  #:use-module (ice-9 source-properties)
  #:use-module (ice-9 weak-tables)
  #:use-module (ice-9 arrays)
  #:export ((make-guardian* . make-guardian)
            module-observe-weak
            (make-object-property* . make-object-property)
            (make-weak-key-hash-table* . make-weak-key-hash-table)
            (make-weak-value-hash-table* . make-weak-value-hash-table)
            (make-doubly-weak-hash-table* . make-doubly-weak-hash-table)
            (weak-key-hash-table?* . weak-key-hash-table?)
            (weak-value-hash-table?* . weak-value-hash-table?)
            (doubly-weak-hash-table?* . doubly-weak-hash-table?)
            (supports-source-properties?* . supports-source-properties?)
            (source-properties* . source-properties)
            (set-source-properties!* . set-source-properties!)
            (source-property* . source-property)
            (set-source-properties* . set-source-property!)
            (cons-source* . cons-source)
            (array-fill!* . array-fill!)
            (array-copy!* . array-copy!)
            (array-copy-in-order!* . array-copy-in-order!)
            (array-map!* . array-map!)
            (array-for-each* . array-for-each)
            (array-index-map!* . array-index-map!)
            (array-equal?* . array-equal?)
            (array-slice-for-each* . array-slice-for-each)
            (array-slice-for-each-in-order* . array-slice-for-each-in-order)))

#;
(define-syntax-rule (define-deprecated name message exp)
  (begin
    (define-syntax rule
      (identifier-syntax
       (begin
         (issue-deprecation-warning message)
         exp)))
    (export rule)))

(define-syntax define-deprecated-trampoline
  (lambda (stx)
    (syntax-case stx ()
      ((_ ((mod proc) . params) exp)
       (let* ((proc* (datum->syntax #'proc
                                    (symbol-append (syntax->datum #'proc) '*)))
              (msg (string-append
                    (symbol->string (syntax->datum #'proc))
                    " in the default environment is deprecated.\n"
                    "Import it from " (object->string (syntax->datum #'mod))
                    " instead.")))
         #`(define* (#,proc* . params)
             (issue-deprecation-warning #,msg)
             exp))))))

(define-syntax define-deprecated-trampolines
  (lambda (stx)
    (syntax-case stx ()
      ((_ mod (proc arg ...) ...)
       #'(begin
           (define-deprecated-trampoline ((mod proc) arg ...)
             (proc arg ...))
           ...)))))

(define-deprecated-trampolines (ice-9 guardians)
  (make-guardian))

(define* (module-observe-weak module observer-id #:optional (proc observer-id))
  (issue-deprecation-warning
   "module-observe-weak is deprecated.  Use module-observe instead.")
  (module-observe module proc))

(define-deprecated-trampolines (ice-9 object-properties)
  (make-object-property)
  (object-properties obj)
  (set-object-properties! obj props)
  (object-property obj key)
  (set-object-property! obj key value))

(define-deprecated-trampoline (((ice-9 weak-tables) make-weak-key-hash-table)
                               #:optional (n 0))
  (make-weak-key-hash-table))
(define-deprecated-trampoline (((ice-9 weak-tables) make-weak-value-hash-table)
                               #:optional (n 0))
  (make-weak-value-hash-table))
(define-deprecated-trampoline (((ice-9 weak-tables) make-doubly-weak-hash-table)
                               #:optional (n 0))
  (make-doubly-weak-hash-table))

(define-deprecated-trampolines (ice-9 weak-tables)
  (weak-key-hash-table? x)
  (weak-value-hash-table? x)
  (doubly-weak-hash-table? x))

(define-deprecated-trampolines (ice-9 source-properties)
  (supports-source-properties? x)
  (source-properties x)
  (set-source-properties! x alist)
  (source-property x k)
  (set-source-property! x k v)
  (cons-source orig x y))

(define-deprecated-trampolines (ice-9 arrays)
  (array-fill! array fill)
  (array-copy! src dst)
  (array-copy-in-order! src dst)
  (array-index-map! array proc))

(define-deprecated-trampoline (((ice-9 arrays) array-map!) dst proc . src*)
  (apply array-map! dst proc src*))
(define-deprecated-trampoline (((ice-9 arrays) array-for-each) proc array . arrays)
  (apply array-for-each proc array arrays))
(define-deprecated-trampoline (((ice-9 arrays) array-equal?) . arrays)
  (apply array-equal? arrays))
(define-deprecated-trampoline (((ice-9 arrays) array-slice-for-each) frame-rank proc . arrays)
  (apply array-slice-for-each frame-rank proc arrays))
(define-deprecated-trampoline (((ice-9 arrays) array-slice-for-each-in-order) frame-rank proc . arrays)
  (apply array-slice-for-each-in-order frame-rank proc arrays))
(define-deprecated-trampoline (((ice-9 arrays) array-cell-ref) array . indices)
  (apply array-cell-ref array indices))
(define-deprecated-trampoline (((ice-9 arrays) array-cell-set!) array val . indices)
  (apply array-cell-set! array val indices))

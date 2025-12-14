;;; gnu.scm --- GNU extensions

;; 	Copyright (C) 2001, 2002, 2003, 2004, 2006, 2024, 2025 Free Software Foundation, Inc.
;;
;; This library is free software; you can redistribute it and/or
;; modify it under the terms of the GNU Lesser General Public
;; License as published by the Free Software Foundation; either
;; version 3 of the License, or (at your option) any later version.
;; 
;; This library is distributed in the hope that it will be useful,
;; but WITHOUT ANY WARRANTY; without even the implied warranty of
;; MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
;; Lesser General Public License for more details.
;; 
;; You should have received a copy of the GNU Lesser General Public
;; License along with this library; if not, write to the Free Software
;; Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA

;;; Commentary:

;; This module is fully documented in the Guile Reference Manual.

;;; Code:

(define-module (srfi srfi-134 gnu)
  #:use-module (srfi srfi-134)
  #:export (ideque-add-front! ideque-add-back! ideque-pop-front ideque-pop-back ideque-pop-front! ideque-pop-back!))

(define (ideque-add-front! ideq value)
  "Adds the obj to the front of ideque. Takes O(1) time. Mutates the ideque."
  (ideque-front-elements-set! ideq (cons value (ideque-front-elements ideq))))

(define (ideque-add-back! ideq value)
  "Adds the obj to the back of ideque. Takes O(1) time. Mutates the ideque."
  (ideque-back-elements-set! ideq (cons value (ideque-back-elements ideq))))

;; get internal accessors for efficiency
(define ideque-remove/internal (@@ (srfi srfi-134) ideque-remove/internal))
(define ideque-front-elements (@@ (srfi srfi-134) ideque-front-elements))
(define ideque-back-elements (@@ (srfi srfi-134) ideque-back-elements))
(define make-ideque (@@ (srfi srfi-134) make-ideque))

;; two further accessors which better match my use-case; these are not in SRFI-134

(define (ideque-pop-front ideq)
  "Returns a cons of the ideque with the front element of ideque removed and the retrieved value, similar to assoc. Returns #f for an empty ideque. Takes O(1) time."
  (define-values (front back value)
    (ideque-remove/internal
     (ideque-front-elements ideq)
     (ideque-back-elements ideq)))
  (if front ;; legal ideque
      (cons
       (make-ideque front back)
       value)
      #f))

(define (ideque-pop-front! ideq)
  "Returns a cons of the ideque with the front element of ideque removed and the retrieved value, similar to assoc. Returns #f for an empty ideque. Takes O(1) time."
  (define-values (front back value)
    (ideque-remove/internal
     (ideque-front-elements ideq)
     (ideque-back-elements ideq)))
  (if (not front)
      #f
      (begin
        (ideque-front-elements-set! ideq front)
        (ideque-back-elements-set! ideq back)
        (cons ideq value))))

(define (ideque-pop-back ideq)
  "Returns a cons of the ideque with the back element of ideque removed and the retrieved value, similar to assoc. Returns #f for an empty ideque. Takes O(1) time."
  (define-values (back front value)
    (ideque-remove/internal
     (ideque-back-elements ideq)
     (ideque-front-elements ideq)))
  (if (not front)
      #f
      (cons
       (make-ideque front back)
       value)))

(define (ideque-pop-back! ideq)
  "Returns a cons of the ideque with the back element of ideque removed and the retrieved value, similar to assoc. Returns #f for an empty ideque. Takes O(1) time."
  (define-values (back front value)
    (ideque-remove/internal
     (ideque-back-elements ideq)
     (ideque-front-elements ideq)))
  (if (not front)
      #f
      (begin
        (ideque-front-elements-set! ideq front)
        (ideque-back-elements-set! ideq back)
        (cons ideq value))))


;;; gnu.scm ends here

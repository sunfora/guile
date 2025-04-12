;;;; json.scm --- JSON reader/writer (ECMA-404)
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
;;;; License along with this library; if not, If not, see
;;;; <https://www.gnu.org/licenses/>.

(define-module (web json)
  #:use-module (ice-9 exceptions)
  #:use-module (ice-9 match)
  #:use-module (ice-9 textual-ports)
  #:export (&json-read-error
            read-json

            &json-write-error
            write-json))

(define-exception-type &json-read-error &error
  make-json-read-error
  json-read-error?)

(define* (read-json #:optional (port (current-input-port)))
  "Parse a JSON-encoded value from @var{port} and return its Scheme
representation.  If @var{port} is unspecified, the current input port is
used."
  (define (fail message)
    (raise-exception
     (make-exception (make-json-read-error)
                     (make-exception-with-origin 'read-json)
                     (make-exception-with-message message)
                     (make-exception-with-irritants (list port)))))
  (define (consume-whitespace)
    (case (peek-char port)
      ((#\space #\tab #\return #\newline)
       (read-char port)
       (consume-whitespace))
      (else (values))))
  (define-syntax-rule (define-keyword-reader name str val)
    (define (name)
      (if (string=? (get-string-n port (string-length str)) str)
          val
          (fail "invalid keyword"))))
  (define-keyword-reader read-true "true" #t)
  (define-keyword-reader read-false "false" #f)
  (define-keyword-reader read-null "null" 'null)
  (define (read-hex-digit)
    (case (peek-char port)
      ((#\0 #\1 #\2 #\3 #\4 #\5 #\6 #\7 #\8 #\9)
       (- (char->integer (read-char port)) (char->integer #\0)))
      ((#\a #\b #\c #\d #\e #\f)
       (+ 10 (- (char->integer (read-char port)) (char->integer #\a))))
      ((#\A #\B #\C #\D #\E #\F)
       (+ 10 (- (char->integer (read-char port)) (char->integer #\A))))
      (else (fail "invalid hex digit"))))
  (define (read-utf16-character)
    (let* ((a (read-hex-digit))
           (b (read-hex-digit))
           (c (read-hex-digit))
           (d (read-hex-digit)))
      (integer->char (+ (* a (expt 16 3)) (* b (expt 16 2)) (* c 16) d))))
  (define (read-escape-character)
    (case (read-char port)
      ((#\") #\")
      ((#\\) #\\)
      ((#\/) #\/)
      ((#\b) #\backspace)
      ((#\f) #\page)
      ((#\n) #\newline)
      ((#\r) #\return)
      ((#\t) #\tab)
      ((#\u) (read-utf16-character))
      (else (fail "invalid escape character"))))
  (define (read-string)
    (read-char port)
    (list->string
     (let lp ()
       (match (read-char port)
         ((? eof-object?) (fail "EOF while reading string"))
         (#\" '())
         (#\\ (cons (read-escape-character) (lp)))
         (char (cons char (lp)))))))
  (define (read-digit-maybe)
    (case (peek-char port)
      ((#\0 #\1 #\2 #\3 #\4 #\5 #\6 #\7 #\8 #\9)
       (- (char->integer (read-char port))
          (char->integer #\0)))
      (else #f)))
  (define (read-integer-maybe)
    (let ((x (read-digit-maybe)))
      (and x
           (let lp ((x x))
             (match (read-digit-maybe)
               (#f x)
               (y (lp (+ (* x 10) y))))))))
  (define (read-fraction)
    (case (peek-char port)
      ((#\.)
       (read-char port)
       (let lp ((mag 10))
         (let ((n (read-digit-maybe)))
           (if n (+ (/ n mag) (lp (* mag 10))) 0))))
      (else 0)))
  (define (read-exponent)
    (case (peek-char port)
      ((#\e #\E)
       (read-char port)
       (case (peek-char port)
         ((#\-)
          (read-char port)
          (expt 10 (- (read-integer-maybe))))
         ((#\+)
          (read-char port)
          (expt 10 (read-integer-maybe)))
         (else
          (expt 10 (read-integer-maybe)))))
      (else 1)))
  (define (read-positive-number-maybe)
    (let ((n (read-integer-maybe)))
      (and n
           (let* ((f (read-fraction))
                  (e (read-exponent))
                  (x (* (+ n f) e)))
             (if (exact-integer? x) x (exact->inexact x))))))
  (define (read-negative-number)
    (read-char port)
    (let ((x (read-positive-number-maybe)))
      (if x (- x) (fail "invalid number"))))
  (define (read-leading-zero-number)
    (read-char port)
    (case (peek-char port)
      ;; Extraneous zeroes are not allowed.
      ((#\0 #\1 #\2 #\3 #\4 #\5 #\6 #\7 #\8 #\9)
       (fail "extraneous leading zero"))
      ((#\e #\E)
       (read-exponent) ; 0 * 10^n is still 0
       0)
      ;; Fractional number.
      ((#\.)
       (let* ((d (read-fraction))
              (e (read-exponent)))
         (exact->inexact (* d e))))
      ;; Just plain zero.
      (else 0)))
  (define (read-key+value-pair)
    (let ((key (read-string)))
      (consume-whitespace)
      (case (read-char port)
        ((#\:)
         (consume-whitespace)
         (cons key (read-value)))
        (else (fail "invalid key/value pair delimiter")))))
  (define (read-object)
    (read-char port)
    (consume-whitespace)
    (case (peek-char port)
      ;; Empty object.
      ((#\})
       (read-char port)
       '())
      (else
       ;; Read first key/value pair, then all subsequent pairs delimited
       ;; by commas.
       (cons (read-key+value-pair)
             (let lp ()
               (consume-whitespace)
               (case (peek-char port)
                 ((#\,)
                  (read-char port)
                  (consume-whitespace)
                  (cons (read-key+value-pair) (lp)))
                 ;; End of object.
                 ((#\})
                  (read-char port)
                  '())
                 (else (fail "invalid object delimiter"))))))))
  (define (read-array)
    (read-char port)
    (consume-whitespace)
    (case (peek-char port)
      ;; Empty array.
      ((#\])
       (read-char port)
       #())
      (else
       (list->vector
        ;; Read the first element, then all subsequent elements
        ;; delimited by commas.
        (cons (read-value)
              (let lp ()
                (consume-whitespace)
                (case (peek-char port)
                  ;; Elements are comma delimited.
                  ((#\,)
                   (read-char port)
                   (consume-whitespace)
                   (cons (read-value) (lp)))
                  ;; End of array.
                  ((#\])
                   (read-char port)
                   '())
                  (else (fail "invalid array delimiter")))))))))
  (define (read-value)
    (consume-whitespace)
    (case (peek-char port)
      ((#\") (read-string))
      ((#\{) (read-object))
      ((#\[) (read-array))
      ((#\t) (read-true))
      ((#\f) (read-false))
      ((#\n) (read-null))
      ((#\-) (read-negative-number))
      ((#\0) (read-leading-zero-number))
      ((#\1 #\2 #\3 #\4 #\5 #\6 #\7 #\8 #\9)
       (read-positive-number-maybe))
      (else (fail "invalid value"))))
  (read-value))

(define-exception-type &json-write-error &error
  make-json-write-error
  json-write-error?)

(define* (write-json exp #:optional (port (current-output-port)))
  "Serialize the expression @var{exp} as JSON-encoded text to @var{port}.
If @var{port} is unspecified, the current output port is used."
  (define (fail message x)
    (raise-exception
     (make-exception (make-json-write-error)
                     (make-exception-with-origin 'write-json)
                     (make-exception-with-message message)
                     (make-exception-with-irritants (list x)))))
  (define (write-char/escape char)
    (match char
      (#\" (put-string port "\\\""))
      (#\\ (put-string port "\\\\"))
      (#\/ (put-string port "\\/"))
      (#\backspace (put-string port "\\b"))
      (#\page (put-string port "\\f"))
      (#\newline (put-string port "\\n"))
      (#\return (put-string port "\\r"))
      (#\tab (put-string port "\\t"))
      (_ (put-char port char))))
  (define (write-string str)
    (put-char port #\")
    (string-for-each write-char/escape str)
    (put-char port #\"))
  (define (write-pair x)
    (match x
      (((? string? key) . value)
       (write-string key)
       (put-char port #\:)
       (write-value value))
      (_ (fail "invalid key/value pair" x))))
  (define (write-object obj)
    (put-char port #\{)
    (match obj
      ((head . rest)
       (write-pair head)
       (let lp ((obj rest))
         (match obj
           (() (values))
           ((head . rest)
            (put-char port #\,)
            (write-pair head)
            (lp rest))
           (_ (fail "invalid object" obj))))))
    (put-char port #\}))
  (define (write-array v)
    (put-char port #\[)
    (match (vector-length v)
      (0 (values))
      (n
       (write-value (vector-ref v 0))
       (do ((i 1 (1+ i)))
           ((= i n))
         (put-char port #\,)
         (write-value (vector-ref v i)))))
    (put-char port #\]))
  (define (write-number x)
    (if (or (exact-integer? x)
            (and (real? x)
                 (inexact? x)
                 ;; NaNs and infinities are not allowed.
                 (not (or (nan? x) (inf? x)))))
        ;; Scheme's string representations of exact integers and floats
        ;; are compatible with JSON.
        (put-string port (number->string x))
        (fail "invalid number" x)))
  (define (write-value x)
    (match x
      (#t (put-string port "true"))
      (#f (put-string port "false"))
      ('null (put-string port "null"))
      (() (put-string port "{}"))
      ((? pair?) (write-object x))
      ((? vector?) (write-array x))
      ((? string?) (write-string x))
      ((? number?) (write-number x))
      (_ (fail "invalid value" x))))
  (write-value exp))

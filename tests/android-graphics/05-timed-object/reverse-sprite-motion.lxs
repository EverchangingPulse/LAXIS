(def e (window-poll w))
(assert-equal 'click (car e))
(assert-equal "reverse" (car (cdr e)))
(assert-equal '(-20) (emit-event 'reverse unit))
(assert-equal 2 (advance-time-ms 20))
(assert-equal 60 (slot sprite 'x))
(assert-equal true (cancel-timer motion))
(assert-equal true (off-event reversal))
true

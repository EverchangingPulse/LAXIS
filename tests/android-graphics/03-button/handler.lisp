(def e (window-poll w))
(assert-equal 'click (car e))
(assert-equal "go" (car (cdr e)))
(set clicks (+ clicks 1))
(assert-equal 1 clicks)
(draw-circle c 160 80 32 (rgb 0 255 0))
(window-render w)
true

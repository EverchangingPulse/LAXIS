(def e (window-poll w))
(assert-equal 'pointer-up (car e))
(assert-equal 0 clicks)
(draw-circle c 160 80 32 (rgb 0 0 255))
(window-render w)
true

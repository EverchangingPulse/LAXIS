(def c (canvas 320 240 (rgb 19 24 35)))
(def w (window "Button" c))
(def clicks 0)
(draw-circle c 160 80 32 (rgb 255 0 0))
(assert-equal 90 (center 320 140))
(assert-equal 180 (anchor 240 3 4 0))
(window-button w "go" "Go" (center 320 140) (anchor 240 3 4 0) 140 40)
(window-render w)
true

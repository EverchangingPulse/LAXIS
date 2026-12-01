(defn sumdown ((n :i64) (acc :i64)) :i64
    (if (= n 0)
        acc
        (sumdown (- n 1) (+ acc n))))

(print (sumdown 1000000 0))
(assert-equal 500000500000 (sumdown 1000000 0))

(defn even-tail (n)
    (if (= n 0) true (odd-tail (- n 1))))

(defn odd-tail (n)
    (if (= n 0) false (even-tail (- n 1))))

(print (even-tail 1000001))
(assert-equal false (even-tail 1000001))

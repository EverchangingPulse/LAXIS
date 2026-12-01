(defn fib-naive (n)
    (if (< n 2) n
        (+ (fib-naive (- n 1)) (fib-naive (- n 2)))))

(defn fib-tail ((n :i64) (a :i64) (b :i64)) :i64
    (if (= n 0) a
        (fib-tail (- n 1) b (+ a b))))

(defn fib-pair (n)
    (if (= n 0) (values 0 1)
        (let-values (((a b) (fib-pair (/ n 2))))
            (let ((c (* a (- (* 2 b) a)))
                  (d (+ (* a a) (* b b))))
                (if (= n (* 2 (/ n 2)))
                    (values c d)
                    (values d (+ c d)))))))

(defn fib-par (n cutoff)
    (if (< n cutoff) (fib-naive n)
        (let-values (((a b) (parallel (fib-par (- n 1) cutoff)
                                      (fib-par (- n 2) cutoff))))
            (+ a b))))

(defn range-stats (lo hi acc count)
    (if (> lo hi) (values acc count)
        (if (= lo hi) (values (+ acc lo) (+ count 1))
            (range-stats (+ lo 1) hi (+ acc lo) (+ count 1)))))

(defn divide-stats (lo hi cutoff)
    (if (< (- hi lo) cutoff)
        (range-stats lo hi 0 0)
        (let ((mid (+ lo (/ (- hi lo) 2))))
            (let-values (((left right)
                          (parallel (divide-stats lo mid cutoff)
                                    (divide-stats (+ mid 1) hi cutoff))))
                (let-values (((ls lc) left) ((rs rc) right))
                    (values (+ ls rs) (+ lc rc)))))))

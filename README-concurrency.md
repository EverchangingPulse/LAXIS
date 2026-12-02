# Concurrent operations

`parallel-map` and `parallel-filter` preserve input order, use isolated worker snapshots and fall back to serial execution on small lists. Callbacks should be pure and return immutable data. The existing `parallel` form is a join point: it waits for all its branches and propagates errors after joining them.

`(semaphore capacity)` creates a shared counting semaphore. `(semaphore-acquire! semaphore timeout-ms)` returns true after taking a permit, or false on timeout. `(semaphore-release! semaphore)` returns a permit and rejects a release beyond capacity. Use `(with-semaphore sem timeout-ms (fn () ...))` to release a successfully acquired permit even if the callback fails; the helper raises an error if acquisition times out.

`(checkpoint count)` creates a one-shot countdown checkpoint. Each `(checkpoint-arrive! checkpoint)` decrements it once; `(checkpoint-await checkpoint timeout-ms)` returns true when all arrivals have occurred, or false on timeout. Repeated arrival after completion is an error. A zero-count checkpoint starts complete.

Synchronization handles are shared explicitly across parallel branches, unlike ordinary mutable collections, which are snapshotted. Timeouts are required and range from 0 to 60000 milliseconds. A zero timeout is a nonblocking check. Waiting inside every worker for work that has not started can starve the bounded worker pool; arrange joins outside those branches or use nonblocking checks. Timeouts are not cancellation and do not guarantee fairness or arrival ordering.

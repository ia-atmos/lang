# Marbles

The operators of Rx (ReactiveX, RxJS) written in Atmos, from the classic
ones to the higher-order ones. Each file has the marble diagram of the
operator in a comment, emits its events (and time, with `emit @:global`),
and prints the output, which `NAME.out` holds: `make test-marbles` runs
them (`tst/run.sh marbles`).

Atmos has the two models of reactive programming: the functional one, of
streams and operators (pipes after an event pattern), and the structured
one, of tasks, `await`, `par` and `watching` (as in Céu and Esterel).
The comment of each file says which one it uses.

| File | Rx | Model |
|---|---|---|
| 01-map-filter-take | map, filter, take | pipes |
| 02-scan | scan | pipes |
| 03-dedup | distinctUntilChanged | pipes |
| 04-pairwise | pairwise, bufferCount | pipes |
| 05-merge | merge | pattern |
| 06-zip | zip | pipes, with a pipe of our own |
| 07-take-until | takeUntil | tasks |
| 08-debounce | debounceTime | tasks |
| 09-throttle | throttleTime | tasks |
| 10-double-click | buffer + filter | tasks |
| 11-drag-drop | switchMap + takeUntil | tasks |
| 12-combine-latest | combineLatest | tasks |
| 13-switch-map | switchMap | tasks |
| 14-merge-map | mergeMap | tasks (pool) |
| 15-concat-map | concatMap | tasks + queue |
| 16-exhaust-map | exhaustMap | tasks |
| 17-timeout-retry | timeout, retry, catchError | tasks |
| 18-game-loop | interval, withLatestFrom, timer | tasks |

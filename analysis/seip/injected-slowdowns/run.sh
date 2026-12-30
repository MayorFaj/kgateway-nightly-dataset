#!/usr/bin/env bash
# Reproduce every number of the injected-slowdown study. Needs a C compiler and Python 3.10+ with numpy; about two minutes.
set -euo pipefail
cd "$(dirname "$0")"
B=$(mktemp -d); trap 'rm -rf "$B"' EXIT
CC=${CC:-cc}
$CC -O2 -Wno-unused-result -o "$B/injected" detect_injected.c -lm
$CC -O2 -Wno-unused-result -DROUND=0 -o "$B/unrounded" detect_injected.c -lm
$CC -O2 -Wno-unused-result -DAGG=0 -o "$B/partial_median" detect_partial.c -lm
$CC -O2 -Wno-unused-result -DAGG=1 -o "$B/partial_max" detect_partial.c -lm
python3 export_series.py results/series.txt
python3 export_series.py results/series_trimmed.txt --drop-known-change

# run a detector program on the 16 series in two halves at once: study PROGRAM SERIES OUT [SEED]
study() { "$B/$1" 0 2 200 ${4:-} < "$2" > "$B/h0" & local p=$!; "$B/$1" 1 2 200 ${4:-} < "$2" > "$B/h1"; wait $p; cat "$B/h0" "$B/h1" > "$3"; }
report() { { python3 summarise.py "$1"; echo; python3 intervals.py "$1"; } > "$2"; }

# main result, then three further seeds, then the series left whole
study injected results/series_trimmed.txt results/injected.txt
report results/injected.txt results/injected-summary.txt
for s in 11 12 13; do study injected results/series_trimmed.txt "$B/s$s" $s; report "$B/s$s" "results/injected-seed$s-summary.txt"; done
study injected results/series.txt "$B/whole"; report "$B/whole" results/injected-whole-series-summary.txt

# fairness checks: only the 12 series that have static limits, and slowdowns that are not rounded up to the next poll
grep '^INJ' results/injected.txt | grep -v controller_restart > "$B/common"; report "$B/common" results/injected-common12-summary.txt
study unrounded results/series_trimmed.txt results/injected-unrounded.txt
report results/injected-unrounded.txt results/injected-unrounded-summary.txt

# slowdowns that hit one value in three
for a in median max; do
  study "partial_$a" results/series_trimmed.txt "results/partial-$a.txt"
  report "results/partial-$a.txt" "results/partial-$a-summary.txt"
done

# recorded data replayed night by night, default seed and ten more
for a in injected partial_max; do
  : > "results/replay-$a.txt"
  for s in 20261222 1 2 3 4 5 6 7 8 9 10; do "$B/$a" 0 1 0 $s < results/series.txt | grep -E '^(ONLINE|FULL)' | sed "s/^/seed=$s /" >> "results/replay-$a.txt"; done
done
python3 three_nights.py results/series.txt > results/replay-three-nights.txt

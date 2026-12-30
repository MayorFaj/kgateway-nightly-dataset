# Injected-slowdown study

How well would different alarms catch a slowdown of known size in the nightly series? The recorded data holds only one confirmed change, an improvement, so this study adds slowdowns to the recorded values and counts what each detector catches. It is the source of the injected-slowdown results in the ICSE 2027 SEIP paper (section "Would trend detection have helped?").

## Method

- **Series:** the paper's 16 nightly series (branch, metric and route count) from 24 July to 21 October 2026.
- **Trimmed series:** three `main` series contain a confirmed or candidate change in mid-August. Their nights before 14 August are dropped, because a real drop hides an injected rise.
- **Slowdowns:** 10, 20, 50 and 100 %, starting on a random night with at least 14 nights before it and 10 after, and lasting to the end of the series. A recorded value is the first poll after the true time, so the true time is drawn at random from the preceding polling step, slowed, and rounded up to the next poll, as the test would have done.
- **Trials:** 200 per series and size, with a fixed random seed. The settings were fixed before the study was run. The gate that must trip three nights running was added after the first results.
- **Detectors:** the deployed static limits; a gate against the median of the previous seven nights with k = 1.5, 2 and 3; the k = 1.5 gate three nights running; and E-divisive at significance 0.05 and 0.01, run night by night.
- **Hit:** an alarm within ten nights of the start. E-divisive must also place the change within two nights of the true start.
- **Net rate:** hits minus the alarms raised in the same windows without the injected slowdown.
- **Intervals:** 95 % intervals resample the 16 series, not the trials, because trials in one series reuse the same nights.

A second experiment slows each value threefold with probability one third, close to the share of slow teardowns in the recorded data, and tracks either the nightly median or the nightly maximum.

## Main result (net rate, 50 % slowdown)

| Detector | Net rate | 95 % interval | Chance alarms |
| --- | --- | --- | --- |
| Static limits (12 series) | 2 % | 0 to 5 | 2 % |
| Relative gate, k = 1.5 | 62 % | 52 to 71 | 15 % |
| k = 1.5, three nights running | 14 % | 10 to 19 | 0 % |
| E-divisive, significance 0.01 | 82 % | 66 to 94 | under 1 % |

## Fairness checks

- **Same 12 series for every detector.** Static limits exist for setup and teardown only. On those 12 series the net rates at 50 % are 76 % for E-divisive at 0.01 (56 to 91), 61 % for the k = 1.5 gate (47 to 72) and 2 % for the limits.
- **No rounding.** Net rates when the slowed values are not rounded up to the next poll:

| Slowdown | E-divisive 0.01, rounded | not rounded | k = 1.5 gate, rounded | not rounded |
| --- | --- | --- | --- | --- |
| 10 % | 16 % | 29 % | 8 % | 2 % |
| 20 % | 51 % | 63 % | 15 % | 6 % |
| 50 % | 82 % | 84 % | 62 % | 45 % |
| 100 % | 92 % | 93 % | 84 % | 85 % |

## Limits

The slowdowns are simulated on data from one project and three branches. Slowdowns that build up gradually were not tested. No detector was reliable at 10 %.

## Files

| File | What it does |
| --- | --- |
| `run.sh` | Rebuilds everything in `results/` (about two minutes; needs a C compiler and Python 3.10+ with numpy) |
| `export_series.py` | Writes the 16 series, whole or trimmed, from `data/nightly/` |
| `detect_injected.c` | Slowdowns that hit every value |
| `detect_partial.c` | Slowdowns that hit one value in three |
| `summarise.py` | Caught, chance and net rates, and the median nights to an alarm |
| `intervals.py` | 95 % intervals |
| `three_nights.py` | Replays the three-nights-running gate on the recorded data |

| Result | Contents |
| --- | --- |
| `results/series.txt`, `results/series_trimmed.txt` | Input series |
| `results/injected.txt`, `results/injected-summary.txt` | Main result, raw counts and summary |
| `results/injected-seed11/12/13-summary.txt` | The same with three other random seeds |
| `results/injected-whole-series-summary.txt` | The same with no nights dropped |
| `results/injected-common12-summary.txt` | The main result on the 12 series that have static limits |
| `results/injected-unrounded*.txt` | The same study without rounding the slowed values |
| `results/partial-median*.txt`, `results/partial-max*.txt` | Slowdowns that hit one value in three; the size column reads 3.00 for threefold |
| `results/replay-injected.txt`, `results/replay-partial_max.txt` | E-divisive on the recorded data, night by night, with 11 seeds, on the nightly median and maximum |
| `results/replay-three-nights.txt` | Alarms of the three-nights-running gate on the recorded data |

In the raw result files, each detector has `hits:chance:` followed by the number of first alarms on nights 1 to 10.

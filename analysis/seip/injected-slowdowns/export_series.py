"""Write the paper's 16 nightly series (24 July to 21 October 2026) as text for the detector programs.

Usage: export_series.py OUT.txt [--drop-known-change]

Each series starts with a line "branch metric routes polling_step limit nights" (limit 0 = no static limit), followed by
one line per night: date, number of values, values in seconds.
With --drop-known-change, the three main-branch series that hold a confirmed or candidate change in mid-August start on
14 August, because a real drop hides an injected rise.
"""
import os, sys
from collections import defaultdict
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
from common import load

LAST = "2026-10-21"
CUT = "2026-08-14"
CHANGED = {("teardown_time_s", "1000"), ("teardown_time_s", "5000"), ("controller_restart_time_s", "5000")}
STEP = {"setup_time_s": 1.0, "teardown_time_s": 0.1, "controller_restart_time_s": 0.5}
LIMIT = {("setup_time_s", "1000"): 30, ("setup_time_s", "5000"): 90,
         ("teardown_time_s", "1000"): 10, ("teardown_time_s", "5000"): 20}

drop = "--drop-known-change" in sys.argv
rows = [r for r in load() if r["date"] <= LAST]
with open(sys.argv[1], "w") as out:
    for branch in ("main", "v2.4.x", "v2.3.x"):
        for metric in STEP:
            for routes in ("1000", "5000"):
                nights = defaultdict(list)
                for r in rows:
                    if r["branch"] == branch and r["routes"] == routes and r[metric] is not None:
                        if not (drop and branch == "main" and (metric, routes) in CHANGED and r["date"] < CUT):
                            nights[r["date"]].append(r[metric])
                if len(nights) < 20:
                    continue
                print(branch, metric, routes, STEP[metric], LIMIT.get((metric, routes), 0), len(nights), file=out)
                for d in sorted(nights):
                    print(d, len(nights[d]), *nights[d], file=out)

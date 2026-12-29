"""The k = 1.5 gate that must trip three nights running, replayed on the recorded series (rises and drops).

Usage: three_nights.py series.txt. Prints one line per alarm: the night it is raised and the first night of the three.
"""
import sys
from statistics import median

K = 1.5
lines = [l.split() for l in open(sys.argv[1])]
i = alarms = 0
while i < len(lines):
    branch, metric, routes, _, _, n = lines[i]
    nights = lines[i + 1:i + 1 + int(n)]
    i += 1 + int(n)
    y = [median(map(float, x[2:])) for x in nights]
    active = False
    for t in range(9, len(y)):
        base = median(y[t - 9:t - 2])
        last = y[t - 2:t + 1]
        trip = all(v > K * base for v in last) or all(v < base / K for v in last)
        if trip and not active:
            alarms += 1
            print(branch, metric, routes, "raised", nights[t][0], "from", nights[t - 2][0], "rise" if last[-1] > base else "drop")
        active = trip
print("alarms:", alarms)

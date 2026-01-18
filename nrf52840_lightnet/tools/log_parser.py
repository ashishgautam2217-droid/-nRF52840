#!/usr/bin/env python3
"""Tiny helper to parse RTT/UART logs that include lines like:

  TX #123 => 0

and compute success rate.

Usage:
  python3 log_parser.py demo.log
"""

import re
import sys

TX_RE = re.compile(r"TX\s+#(?P<n>\d+)\s+=>\s+(?P<code>\d+)")


def main(path: str) -> int:
  total = 0
  ok = 0
  with open(path, "r", encoding="utf-8", errors="ignore") as f:
    for line in f:
      m = TX_RE.search(line)
      if not m:
        continue
      total += 1
      code = int(m.group("code"))
      if code == 0:
        ok += 1
  if total == 0:
    print("No TX lines found")
    return 1
  print(f"TX total={total} ok={ok} success={(ok/total)*100:.2f}%")
  return 0


if __name__ == "__main__":
  if len(sys.argv) != 2:
    print("Usage: log_parser.py <logfile>")
    sys.exit(2)
  sys.exit(main(sys.argv[1]))

#!/usr/bin/env python3
"""Submit an Advent of Code answer.

Usage:
  scripts/submit.py 3 12345           # day 3; the part is worked out from the puzzle page
  scripts/submit.py 3 12345 --part 2
  scripts/submit.py 3                 # runs build/day-03 on inputs/main.in, offers its last value

AoC has no official API: this posts the same form as the website, with the
session cookie fetch.py uses. Answers AoC rejected are kept in
day-XX/.submissions so the same wrong answer is never sent twice.
"""

import argparse
import re
import subprocess
import sys
import urllib.error
import urllib.parse
import urllib.request

from fetch import ROOT, UA, YEAR, aoc_now, get, session, strip_tags


def post(url: str, data: dict, cookie: str) -> str:
    req = urllib.request.Request(
        url,
        data=urllib.parse.urlencode(data).encode(),
        headers={
            "User-Agent": UA,
            "Cookie": f"session={cookie}",
            "Content-Type": "application/x-www-form-urlencoded",
        },
    )
    with urllib.request.urlopen(req, timeout=15) as r:
        return r.read().decode()


def next_part(page: str) -> int | None:
    """1 or 2, or None when both parts are solved."""
    if "Both parts of this puzzle are complete" in page:
        return None
    return 2 if "--- Part Two ---" in page else 1


def answer_from_program(day: int) -> str:
    exe, inp = ROOT / "build" / f"day-{day:02d}", ROOT / f"day-{day:02d}" / "inputs" / "main.in"
    subprocess.run(["make", "--no-print-directory", f"DAY={day}"], cwd=ROOT, check=True)
    out = subprocess.run([exe], stdin=inp.open(), capture_output=True, text=True, check=True).stdout
    lines = [l.strip() for l in out.splitlines() if l.strip()]
    if not lines:
        sys.exit("the program printed nothing")
    value = lines[-1].rsplit("=", 1)[-1].strip()  # "res=42" -> "42"
    print(f"last line of output: {lines[-1]}")
    if input(f"submit {value!r}? [y/N] ").strip().lower() != "y":
        sys.exit("not submitted")
    return value


def main() -> int:
    ap = argparse.ArgumentParser(description="Submit an AoC answer")
    ap.add_argument("day", type=int, nargs="?", help="day number (default: today)")
    ap.add_argument("answer", nargs="?", help="default: the last value build/day-XX prints")
    ap.add_argument("--part", type=int, choices=(1, 2), help="default: the next unsolved part")
    ap.add_argument("--year", type=int, default=YEAR or aoc_now().year)
    args = ap.parse_args()

    day = args.day or aoc_now().day
    cookie = session()
    if not cookie:
        print("no session cookie: set $AOC_SESSION or write it to .aoc-session", file=sys.stderr)
        return 1
    base = f"https://adventofcode.com/{args.year}/day/{day}"

    part = args.part
    if part is None:
        part = next_part(get(base, cookie))
        if part is None:
            print(f"Day {day}: both parts are already solved.")
            return 0

    answer = (args.answer or answer_from_program(day)).strip()
    log = ROOT / f"day-{day:02d}" / ".submissions"
    tried = log.read_text().splitlines() if log.exists() else []
    for line in tried:
        p, a, verdict = line.split("\t", 2)
        if p == str(part) and a == answer:
            print(f"Already rejected: day {day} part {part} = {answer} ({verdict}). Not sent.")
            return 1

    print(f"Day {day} part {part}: submitting {answer}")
    try:
        page = post(f"{base}/answer", {"level": part, "answer": answer}, cookie)
    except urllib.error.HTTPError as e:
        print(f"HTTP {e.code} (session cookie expired?)", file=sys.stderr)
        return 1
    m = re.search(r"<article>(.*?)</article>", page, re.S)
    msg = re.sub(r"\s+", " ", strip_tags(m.group(1) if m else page)).strip()
    msg = re.sub(r"\s*\[Return to .*?\]", "", msg)
    print(msg)

    if "That's the right answer" in msg:
        if part == 1:
            print("\nFetching part 2...")
            subprocess.run([sys.executable, ROOT / "scripts" / "fetch.py", str(day)], cwd=ROOT)
        return 0
    if "not the right answer" in msg:
        verdict = "too high" if "too high" in msg else "too low" if "too low" in msg else "wrong"
        with log.open("a") as f:
            f.write(f"{part}\t{answer}\t{verdict}\n")
    return 1


if __name__ == "__main__":
    sys.exit(main())

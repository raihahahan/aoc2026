#!/usr/bin/env python3
"""Scaffold an Advent of Code day: day-XX/main.cpp, day-XX/qn.txt, day-XX/inputs/{test,main}.in

Usage:
  scripts/fetch.py            # today's puzzle (AoC unlocks at midnight US Eastern)
  scripts/fetch.py 5          # a specific day
  scripts/fetch.py 5 --force  # overwrite inputs/qn.txt (never overwrites main.cpp)

Session cookie (needed for main.in and part 2 text), first match wins:
  $AOC_SESSION, or the file .aoc-session in the repo root.
Get it from browser devtools -> Application -> Cookies -> adventofcode.com -> "session".
"""

import argparse
import html
import os
import re
import shutil
import sys
import urllib.error
import urllib.request
from datetime import datetime, timedelta, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
YEAR = int(re.sub(r"\D", "", ROOT.name) or 0) or None  # "aoc2026" -> 2026
UA = "aoc-scaffold-script (python urllib)"


def aoc_now() -> datetime:
    # Puzzles unlock at 00:00 EST (UTC-5); AoC doesn't observe DST in December.
    return datetime.now(timezone.utc) - timedelta(hours=5)


def session() -> str | None:
    if s := os.environ.get("AOC_SESSION"):
        return s.strip()
    f = ROOT / ".aoc-session"
    return f.read_text().strip() if f.exists() else None


def get(url: str, cookie: str | None) -> str:
    req = urllib.request.Request(url, headers={"User-Agent": UA})
    if cookie:
        req.add_header("Cookie", f"session={cookie}")
    with urllib.request.urlopen(req, timeout=15) as r:
        return r.read().decode()


def strip_tags(s: str) -> str:
    return html.unescape(re.sub(r"<[^>]+>", "", s))


def to_text(article_html: str) -> str:
    s = re.sub(r"</(p|h2|pre|li)>", "\n\n", article_html)
    s = re.sub(r"<li>", "- ", s)
    s = strip_tags(s)
    return re.sub(r"\n{3,}", "\n\n", s).strip() + "\n"


def pick_example(article_html: str) -> str | None:
    """Pick the block most likely to be the sample input: prefer a block right
    after 'for example' / 'example', otherwise the largest multi-line block."""
    blocks = list(re.finditer(r"<pre><code>(.*?)</code></pre>", article_html, re.S))
    if not blocks:
        return None
    for m in blocks:
        before = strip_tags(article_html[max(0, m.start() - 300) : m.start()]).lower()
        lead = before.rsplit("\n\n", 1)[-1]  # the paragraph right before the block
        if "example" in lead and m.group(1).count("\n") > 1:
            return strip_tags(m.group(1))
    return strip_tags(max(blocks, key=lambda m: len(m.group(1))).group(1))


def write(path: Path, content: str, force: bool) -> None:
    if path.exists() and path.stat().st_size and not force:
        print(f"  skip   {path.relative_to(ROOT)} (exists; --force to overwrite)")
        return
    path.write_text(content)
    print(f"  wrote  {path.relative_to(ROOT)}")


def main() -> int:
    ap = argparse.ArgumentParser(description="Scaffold an AoC day")
    ap.add_argument("day", nargs="?", type=int, help="day number (default: today)")
    ap.add_argument("--year", type=int, default=YEAR or aoc_now().year)
    ap.add_argument("--force", action="store_true", help="overwrite qn.txt / inputs")
    args = ap.parse_args()

    now = aoc_now()
    day = args.day
    if day is None:
        if now.month != 12 or now.year != args.year:
            print(f"Not December {args.year} in AoC time; pass a day explicitly.", file=sys.stderr)
            return 1
        day = now.day
    if not 1 <= day <= 25:
        print(f"Bad day: {day}", file=sys.stderr)
        return 1

    d = ROOT / f"day-{day:02d}"
    (d / "inputs").mkdir(parents=True, exist_ok=True)
    print(f"Day {day} ({args.year}) -> {d.relative_to(ROOT)}/")

    main_cpp = d / "main.cpp"
    if not main_cpp.exists() or not main_cpp.stat().st_size:
        shutil.copy(ROOT / "template.cpp", main_cpp)
        print(f"  wrote  {main_cpp.relative_to(ROOT)} (from template.cpp)")
    else:
        print(f"  skip   {main_cpp.relative_to(ROOT)} (exists)")

    cookie = session()
    base = f"https://adventofcode.com/{args.year}/day/{day}"
    ok = True

    try:
        page = get(base, cookie)
        articles = re.findall(r'<article class="day-desc">(.*?)</article>', page, re.S)
        if not articles:
            raise ValueError("no puzzle text found (not unlocked yet?)")
        title = strip_tags(re.search(r"<h2>(.*?)</h2>", articles[0]).group(1))
        print(f"  {title}")
        write(d / "qn.txt", "\n".join(to_text(a) for a in articles), args.force or len(articles) > 1)
        ex = pick_example(articles[0])
        if ex:
            write(d / "inputs" / "test.in", ex, args.force)
        else:
            print("  warn   no example block found; test.in left empty")
            (d / "inputs" / "test.in").touch()
        # Many-example days: also dump every multi-line block as exN.in (make run IN=ex3).
        blocks = [strip_tags(b) for b in re.findall(r"<pre><code>(.*?)</code></pre>", articles[0], re.S)]
        blocks = [b for b in blocks if b.count("\n") > 1]
        if len(blocks) > 1:
            for i, b in enumerate(blocks, 1):
                write(d / "inputs" / f"ex{i}.in", b, args.force)
    except (urllib.error.URLError, ValueError) as e:
        print(f"  error  puzzle page: {e}", file=sys.stderr)
        (d / "inputs" / "test.in").touch()
        ok = False

    if not cookie:
        print("  warn   no session cookie: set $AOC_SESSION or write it to .aoc-session", file=sys.stderr)
        (d / "inputs" / "main.in").touch()
        return 1
    try:
        write(d / "inputs" / "main.in", get(f"{base}/input", cookie), args.force)
    except urllib.error.HTTPError as e:
        hint = " (session cookie expired?)" if e.code in (400, 500) else ""
        print(f"  error  input: HTTP {e.code}{hint}", file=sys.stderr)
        (d / "inputs" / "main.in").touch()
        ok = False

    if ok:
        print(f"\nReady. make run DAY={day} IN=test")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())

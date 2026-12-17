# aoc2026

Note: all the scripting utils (Makefile, fetch, submit etc) were claude coded. Solutions are my own. The following were AI assisted: d7p2, d8p2, d9p2, d10p2, d11p2

## Setup

Copy the `session` cookie from adventofcode.com (browser devtools, Application, Cookies) into `.aoc-session`, or set `AOC_SESSION` (gitignored)

## Daily use

```sh
make today                # create day-XX/ with main.cpp, qn.txt, inputs/test.in and inputs/main.in
make run IN=<test_file>   # build and run on the example
make submit               # submit; the answser is picked automatically
                          # need to cout << ans in int main()
```

After a correct part 1, `submit` fetches the part 2 text into `qn.txt`.

## More

| Command | What it does |
|---|---|
| `make fetch DAY=5` | Set up a specific day (`FORCE=1` overwrites inputs and `qn.txt`, never `main.cpp`) |
| `make run IN=ex2` | Run on another input in `inputs/` (days with several examples get `ex1.in`, `ex2.in`, ...) |
| `make submit` | Run on `main.in` and offer the last value printed (after `=`) for submitting |
| `make submit ANS=123 PART=2` | Choose the part yourself |
| `make format` | clang-format every source file |
| `make clean-all` | Remove `build/` |

Every command uses the latest `day-XX` unless you give `DAY=N` (e.g. `DAY=3` or `DAY=03`).

Answers AoC rejects are saved in `day-XX/.submissions`, and the same one is never sent twice.

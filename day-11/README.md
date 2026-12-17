## Part 1

Used this as an opportunity to write a recursive descent parser

1. String statement => Lexer => stream of tokens
2. Stream of tokens => Parser => AST
3. AST => evaluate to get `acc`

**Grammar**:
```
program    := stmt*
stmt       := assign ('if' comparison)?
assign     := 'acc' '=' expr
comparison := expr (('<' | '>') expr)?
expr       := term (('+' | '-') term)*
term       := NUM | 'acc'
```

## Part 2

Start at the bottom with `acc=2026`, move up one line at a time. At each line, identify the set of values `acc` could have had before this line, so that it has one of the allowed values after it. That "before" set is called the line's preimage. When you reach the top, the set you have is exactly the inputs that end at 2026. (note: this was AI assisted)

### 1. Lines without `if`
- `acc = acc + -359` always runs. If `acc` is 2026 afterwards, it must have been `2026 + 359 = 2385` before. This is a shift (`acc + X`)
- `acc = 4769 - acc` would work the same way: if it's `v` afterwards, it was `4769 − v` before. This is a flip (`X - acc`)
### 2. Lines with `if`
- `acc = 4769 - acc if acc < 2385`, and we want 2385 afterwards. Two cases:
	1. Line didn't run. Then `acc` was already 2385, and the condition must have been false: `2385 < 2385` is false, so 2385 is possible.
	2. Line ran. Then `4769 − u = 2385`, so `u = 2384`, and the condition must have been true: `2384 < 2385` is true, so 2384 is possible.

So one number split into two candidates. Each case still has to pass the conditional, so sometimes only one survives (or none).
### 3. Brute force vs ranges

Every `if` line can split each candidate into two. A brute force approach causes the set to grow out of control. However, looking at the example's input:
```
412, 415, 416, 421, 422, 423, 424, 429, 430, ...
```

The numbers come in runs: `415–416`, `421–424`, ... All 40 answers fit into 19 ranges. Instead of storing `421, 422, 423, 424`, store the range `[421, 424]`. Every step maps a range to at most two ranges:
- **Shift** (`acc + X`): a range moves as a whole. `[10, 20]` => `[10 + X, 20 + X]`.
- **Flip** (`X − acc`): a range is mirrored, which reverses its ends. `[10, 20]` => `[X − 20, X − 10]`.
- **Condition** (`if acc < Y`): this cuts the number line at a single point, so a range is cut into at most two pieces: the part below Y and the part above.

Furthermore, after every line, ranges that overlap or touch are merged: `[2384, 2384]` and `[2385, 2385]` become `[2384, 2385]`. This keeps the list short.
### 4. Example with ranges

1. Start with the range `[2026, 2026]`
2. **Line 12:** `acc = acc + -359`, with no `if`. Undo the shift by adding 359. `[2026, 2026]` =>  `[2385, 2385]`
3. **Line 11:** `acc = 4769 - acc if acc < 2385`. The condition is true for `acc <= 2384` and false for `acc >= 2385`.
	- Didn't run: keep the part of `[2385, 2385]` where the condition is false (`>= 2385`), which is `[2385, 2385]`.
	- Ran: undo the flip: `[4769 − 2385, 4769 − 2385] = [2384, 2384]`. Keep the part where the condition is true (`<= 2384`), which is `[2384, 2384]`.
	- Combine the two: `[2384, 2384]` and `[2385, 2385]` touch, so they merge into `[2384, 2385]`.
4. **Line 10:** `acc = acc + -1 if acc < 2384`. The condition is true for `<= 2383` and false for `>= 2384`.
	- Didn't run: the part of `[2384, 2385]` that is `>= 2384`, which is `[2384, 2385]`.
	- Ran: undo by adding 1: `[2385, 2386]`. The part that is `<= 2383` is empty.
	- Result: `[2384, 2385]`
5. **Line 9:** `acc = 4765 - acc if acc < 2382`. The condition is true for `<= 2381` and false for `>= 2382`.
	- Didn't run: the part of `[2384, 2385]` that is `>= 2382`, which is
	  `[2384, 2385]`.
	- Ran: undo the flip: `[4765 − 2385, 4765 − 2384] = [2380, 2381]`. The part
	  that is `<= 2381` is `[2380, 2381]`.
	- Result: two ranges, `[2380, 2381]` and `[2384, 2385]`.

Keep going to line 1 in the same way. At the top we're left with the 19 ranges listed in section 4. Adding up their sizes gives 40.
### 5. Ranges (`IntervalSet`)
```cpp
using Interval = pair<long long, long long>;   // [lo, hi], both included
using IntervalSet = vector<Interval>; // sorted, no overlaps
```

| helper            | what it does                                                                    |
| ----------------- | ------------------------------------------------------------------------------- |
| `normalise(s)`    | sorts the ranges and merges any that overlap or touch (`lo <= previous hi + 1`) |
| `intersect(s, r)` | keeps only the parts of `s` that lie inside the range `r`                       |
| `unite(a, b)`     | puts both sets together, then normalises                                        |
| `complement(r)`   | everything outside `r`. Used to turn "condition true" into "condition false"    |
### 6. Reading a line as a formula 

To undo a line, the code needs it in a simple form. Every expression in this language can be written as `a · acc + b`:

| expression | `a · acc + b` | `{a, b}` |
|---|---|---|
| `57` | `0 · acc + 57` | `{0, 57}` |
| `acc` | `1 · acc + 0` | `{1, 0}` |
| `acc + 48` | `1 · acc + 48` | `{1, 48}` |
| `93 - acc` | `−1 · acc + 93` | `{−1, 93}` |
Each node's `affine()` method returns its `{a, b}`:
- `NumNode` returns `{0, val}`
- `VarNode` returns `{1, 0}`
- `BinOpNode` with `+` adds its children's pairs, and with `-` subtracts them. For `93 - acc`, that's `{0, 93} − {1, 0} = {−1, 93}`.
- So `a = 1` means the line is a shift and `a = −1` means it's a flip.
#### 6.1 Undoing an assignment (`AssgnNode::preimage`)

After the line, `acc = a · before + b`. So:
- `a = 1`: `before = after − b`. Every range moves. `[lo, hi]` => `[lo − b, hi − b]`.
- `a = −1`: `before = b − after`. Every range is mirrored, and its ends swap places. `[lo, hi]` => `[b − hi, b − lo]`.
#### 6.2 Undoing when condition is true (`BinOpNode::trueRegion`)

The condition `lhs < rhs` is rewritten as `lhs − rhs < 0`, which is `a · acc + b < 0`.
- **`a = 1`:** `acc + b < 0` means `acc < −b`, i.e. the range `[NEG_INF, −b − 1]`. For `>`, it's `[−b + 1, POS_INF]`.
- **`a = −1`:** `−acc + b < 0` means `acc > b`, so the direction swaps: the range is `[b + 1, POS_INF]` for `<`, and `[NEG_INF, b − 1]` for `>`.
- For example, `acc < 460` is `acc − 460 < 0`, so `a = 1` and `b = −460`, which gives `[NEG_INF, 459]`.
#### 6.3 Undoing an `if` line (`IfNode::preimage`)

These are the two cases from section 3, done on ranges:
```cpp
Interval yes = cond_expr->trueRegion();// the line runs
Interval no  = complement(yes);      // line doesn't run
return unite(intersect(after, no),                          // didn't run
             intersect(statement->preimage(after), yes));   // ran
```
- Didn't run: the value didn't change, so it's `after` itself, but only where the condition is false.
- Ran: undo the assignment with `statement->preimage(after)`, then keep only the values where the condition is true.
### 7. Final program (`ProgramNode::countInputs`)

```cpp
IntervalSet s = {{target, target}};            // start: 2026
for (statements from last to first)
    s = statement->preimage(s);                // step one line up
return sum of (hi - lo + 1) over all ranges;   // how many numbers
```
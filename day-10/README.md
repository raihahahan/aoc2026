## Part 2

Each robot sits in its own walled-off maze with one shelter `S` (note: may not be the most legit way, as I had to look at the input for this observation) (note2: this was AI assisted)

### 1. Brute force

A state is a snapshot of every robot's position.
- BFS explores every state in order of distance
- 12 robots with ~17 cells each => up to 17^12 ~ 6 x 10^14 states
- Ran out of memory on both CPU and GPU

### 2. A*

Explore promising states first. Every state in the queue has:
- `g`: moves made so far
- `h`: an estimate of moves still needed, which must never overestimate
- `f = g + h`: priority queue always takes the smallest `f`

Badly tangled states get a large `h` and get pushed to the back of the queue, usually never explored. (note: with `h = 0` everywhere, A* is just BFS)

### 3. Heuristic: worst pair

- Choice 1: Look at one robot at a time. Robot A needs at least its own maze distance to `S`. Not the best choice as it ignores robots needing opposite moves.
- Choice 2: Look at two robots at a time. For a pair, compute exactly how many broadcasts get both home together. Estimated ~17 x 17 = 289 position pairs.

Getting all robots home is at least as hard as getting any two home, so `h(state) = max over all robot pairs of pairDist`. If any pair is `INF` (can never both be home), the state is a dead end and gets skipped.

Example: A's shelter is 2 steps right, B's is 2 steps left. 
- Choice 1: each needs 2
- Choice 2: Together, R helps A but pushes B away. The pair answer might be 6, which is closer to the true answer

### 4. Pair table (`pairDist`)

For every pair of mazes `(a, b)` and cells `(i, j)`:
```
pairDist[{a, b}][i*size(b) + j] = fewest broadcasts to get both robots home
```
Computed with one BFS backwards from the goal instead of one BFS per start:
1. `back`: every move reversed (i.e `to` can be reached from here)
2. Start from every pair-state with both robots on `S` (distance 0)
3. Spread backwards. Anything never reached remains as `INF`

### 5. Search

```cpp
push (h(start), 0, start)
while queue not empty:
    pop smallest f                     // (f, g, state)
    if g > cache[state]: skip          // found a shorter way since
    if every robot on S: return g 
    for each of 4 directions:
        move robots (if wall/edge or another robot: stay)
        skip if nothing moved, already reached in <= g+1 moves, or h == INF
        cache[next] = g + 1
        push (g + 1 + h(next), g + 1, next)
```

- Setup before the loop: flood fill each maze (`area`, `cells`), number its cells (`local`), and precompute every move (`step[a][i][d]`)


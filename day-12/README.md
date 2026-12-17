### 1. Brute force

Each expansion makes the map 19 times wider:
- initial diagram: 19 rooms wide
- 1 expansion: 361 rooms wide
- 2 expansions: 6859 rooms wide
- 8 expansions: 19^9 rooms wide x 19 cells per room = 19^10 ~ 6 x 10^12 cells wide
Any path from the left edge to the right edge is at least as long as the map is wide, so the answer is trillions of steps.
### 2. Observation 1

In every room, the 4 openings are exactly in the middle of each side (note: may not be the most legit way as I had to look at the input). Below is room `2` from the example (`N`, `S`, `W`, `E` mark the doors):
```
    N
  ##.##
  #..##
W ..#.. E
  ##..#
  ##.##
    S
```
- from `N`: down, left, down, left reaches `W`, so N-W is connected with 4 steps
- from `E`: left, down, left, down reaches `S`, so E-S is connected with 4 steps

So from the outside, room `2` is just a pipe tile with two bends:
```
   N
   │
W──┘  ┌──E
      │
      S
```

We can represent this as a 4x4 table:

| from \ to | N   | S   | W   | E   |
| --------- | --- | --- | --- | --- |
| **N**     | 0   | x   | 4   | x   |
| **S**     | x   | 0   | x   | 4   |
| **W**     | 4   | x   | 0   | x   |
| **E**     | x   | 4   | x   | 0   |
### 3. Observation 2: a big block is also a pipe tile

Take one room type and expand it once. You get a 19×19 grid of rooms, a block. Its outer edge has 19 doors per side. However: (note: again, may not be the most legit way as I had to look at the input, with Claude's help)
- Only the 4 middle doors on the block's edge lead anywhere. Every other door on the edge opens into a dead end
- Those 4 middle doors connect in exactly the same pattern as the room type's own mundane diagram.

So from the outside, a block looks like one giant room of the same type. It has the same 4 doors and the same pipe shape, only the distances are bigger. Since a block behaves like a room, a block of blocks behaves like a room too, and so on at every depth. At any size, a block of type X is fully described by a 4×4 door-distance table. Write it as `D[k][X]`, where `k` is the depth:

| depth | what it is                         | size                |
| ----- | ---------------------------------- | ------------------- |
| 0     | one mundane room                   | 19 x 19 cells       |
| 1     | a 19x19 grid of depth-0 rooms      | 361 x 361 cells     |
| k     | a 19×19 grid of depth-(k−1) blocks | 19^{k+1} cells wide |
| 9     | the whole workshop                 | 19^{10} cells wide  |
### 4. Building one depth from the one below

To get `D[k][X]`, look at X's recursive diagram: a 19x19 grid of room names. Each name stands for a depth-(k−1) block whose table we already have. Here is a 2x3 corner of that grid:

```
   ┌───────────┐ 1 ┌───────────┐ 1 ┌───────────┐
   │     N     │   │     N     │   │     N     │
   │ W  [a] E ─┼───┼─ W [b]  E─┼───┼─ W [c] E  │
   │     S     │   │     S     │   │     S     │
   └─────┼─────┘   └─────┼─────┘   └─────┼─────┘
         │ 1             │ 1             │ 1
   ┌─────┼─────┐   ┌─────┼─────┐   ┌─────┼─────┐
   │     N     │ 1 │     N     │ 1 │     N     │
   │ W  [d] E ─┼───┼─ W [e]  E─┼───┼─ W [f]  E │
   │     S     │   │     S     │   │     S     │
   └───────────┘   └───────────┘   └───────────┘
```

This is a graph:
- Nodes: the 4 doors of every child block, i.e. `(row, col, side)`. 19 x 19 x 4 ~ 1,400 nodes.
- Edges inside a child: door A to door B of child `[a]`, with weight `D[k−1][a][A->B]` (skip it if they are not connected).
- Edges between children: `E` of one child to `W` of the child on its right, and `S` to `N` of the child below, each with weight **1**.

Run Dijkstra from each of the block's 4 middle doors. Repeat for every room type at depth 1, then depth 2, ..., up to depth 9.

```cpp
for (int i = 0; i < 9; ++i) {
  for (const auto& [c, dep] : rooms) {
      table = compose(dep.rec, tables);
      nxt_tables[c] = table;
  }
  tables = std::move(nxt_tables);
}
```

### 5. Final answer

The whole workshop is room "T" at depth 9, which is the initial diagram, 8 expansions and the mundane step. A path from the left edge to the right edge goes from its middle `W` door to its middle `E` door, so
```
answer = tables['T'][Side::W][Side::E];
```


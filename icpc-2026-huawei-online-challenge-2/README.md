# chasing three points

### ICPC 2026 Online Challenge 2 powered by Huawei / Multi-Agent Collaboration Routing

[Problem A](https://codeforces.com/contest/2291/problem/A) / [Standings](https://codeforces.com/contest/2291/standings) / [V31 source](solution.cpp)

912.152 points. 604th out of 7,341 ranked entries in the captured standings (top 8.23%). I was aiming for 915.

![Recorded Codeforces standings](assets/standings.png)

A quick note: I used AI extensively for the solver and test code. I ran submissions, compared results and decided what to try next. This is not an optimal solution.

## 1. A permutation, but not just any permutation

We need an ordering of agents. Every agent has a length, a price, a quality contribution and a permitted interval of positions. Dependencies say which agents must precede others. Adjacent agents contribute gains and risks. The total cost must stay within budget.

Take four agents, with A required before C. Suppose B can only occupy positions 1 or 2.

```text
B A D C    valid with respect to these two constraints
A D B C    invalid: B is too late
C B A D    invalid: C precedes A
```

Even the first ordering still needs a budget check. So we check the constraints before comparing scores.

## 2. The cost of putting someone first

Let `p[k]` be the agent at position k, `l[i]` its length, `w[i]` its price, and `B` the budget. In the implementation, the order-independent cost is `C0`. The order-dependent cost is:

```math
C(p)=C_0+\sum_{k=1}^{n}w_{p_k}\sum_{j<k}l_{p_j}
```

For two neighboring agents A and B, their order-dependent pair cost is `l[A] * w[B]` if A goes first, and `l[B] * w[A]` otherwise. Everything outside the pair contributes equally to both orders.

![Two possible orders and their costs](assets/pair-cost.svg)

There's a useful shortcut here (Smith's rule): for positive prices, sort by increasing `length / price` to minimize this part of the cost in the unconstrained case. The code compares cross-products instead of dividing. Dependencies and position windows prevent blindly sorting the whole route; the rule is a useful starting point, not a complete solution.

## 3. What are we actually maximizing?

The following is the **internal log objective implemented in V31**, not the contest's displayed points formula. `Q` is the sum of fixed quality contributions, `G` is the sum of consecutive gains and `R` the sum of consecutive risks, in the solver's integer-scaled representation (decimal inputs are multiplied by 1000).

```math
f(p)=\log(Q+G(p))-\frac{C(p)}{B}-0.000002R(p)
```

The implementation clamps the log argument away from zero. The leading sentinel has zero-initialized edge contributions. The evaluator walks the route once and accumulates cost, gain and risk. The final judge score is a separate quantity.

The logarithm is useful because an incremental gain has diminishing returns. Around a current total `T = Q + G`, the first-order change is approximately `deltaG / T - deltaC / B - 0.000002 * deltaR`. This motivates cheap linearized move rankings. Promising routes still get evaluated with the actual internal objective.

## 4. Getting a route before trying to improve it

The source starts with `prepare()`: a topological pass propagates lower position bounds and ancestor bitsets. A reverse pass propagates upper bounds and descendants. An agent with three distinct ancestors cannot occupy any of the first three positions. Similarly, descendants need room after it.

`initialize()` tries a small-instance frontier search, then several forward and reverse constructions, cost reduction and budget repair. It retains both a cheapest route and the best feasible route found. `legal()` checks the permutation, windows, ancestors and recomputed totals; `validate()` adds the budget check.

![Solver flow](assets/solver-flow.svg)

One caveat: the final fallback prints the cheapest route if the best route fails validation. That is not a proof of feasibility on arbitrary unseen inputs. All 25 recorded V31 judge tests passed, but the distinction matters.

## 5. Moving blocks instead of starting over

A single relocation can change several adjacency terms and the relative order of many pairs. Recomputing every route after every proposed move would be expensive. V31 maintains positions, prefix sums and incremental cost/gain/risk changes. It uses relocations, adjacent block exchanges and longer chains of changes.

```text
before:  ... A B | C D | E F ...
after:   ... A B | E F | C D ...
```

The internal edges of each block survive. Boundary edges change, and the pair cost between the exchanged blocks changes. If X and Y are consecutive blocks, their cross-cost is `sumLength(X) * sumPrice(Y)` before swapping and `sumLength(Y) * sumPrice(X)` afterwards. So we can calculate the change from the block totals alone.

The search also checks position windows and dependencies. A move that looks great in the edge matrix can be illegal for reasons entirely unrelated to those edges.

`walk()` and the local move routines use randomized thermal perturbations. The main search runs up to 24 phases with changing weights and periodically returns to the best route. This gives the search a chance to leave a local optimum without losing the best feasible answer already found.

## 6. Dynamic programming and beam search

Swapping nearby agents only gets us so far. V31 also tries three larger searches.

**Recombination (`recombine`).** Store several promising routes. At a given position, two prefixes with the same set of agents can potentially be joined to alternative suffixes. Their total prefix length is identical; the last agent still matters for adjacency. The implementation uses XOR fingerprints for prefix sets, groups compatible states, stores backpointers and reconstructs a candidate. Hashing is a heuristic shortcut, so the resulting route is evaluated and validated before it can replace the incumbent.

**Restricted ordering (`interleave`).** Rather than enumerate all permutations, the code considers a restricted window of blocks. A bitmask tracks which of the next blocks have already been placed. This is a Balas-Simonetti-style neighborhood: larger than a single swap, much smaller than unrestricted permutation search.

**Beam rebuilding (`rebuild`).** Keep a bounded collection of partial routes at each depth. Expand ready agents, respect expiring position windows, estimate future cost and retain the most promising states. The implementation stores parents to reconstruct completed routes. For sufficiently dependency-dense inputs (`n >= 40`, at least `6*n` direct dependencies), V31 can invoke a forward beam of width 1152 and a reverse beam of width 950, if time remains. This is not the strategy used unconditionally on every input.

For example, with beam width 2, we keep only two partial routes after each step. A third route might eventually be better, but we never get to see it. A wider beam explores more possibilities and costs more time.

## 7. The experiments

![Recorded score milestones](assets/progression.svg)

The [experiment log](experiments/version-history.csv) separates local comparisons from judge results. Local scores from different generated datasets are not directly comparable.

| Experiment | What happened |
| --- | --- |
| V8 vs V6 | +0.4842 average aggregate points across two local runs on 25 inputs |
| V9 vs V6 | +0.708 on 25 fresh local inputs; +0.753 on 16 large inputs |
| V10 | Mixed results; independent Python scorer agreed on 364 checks according to the development log |
| V26 | +0.476 locally against V14, but only 911.934 on the judge |
| V31 | 912.152 on the recorded judge run |
| V33 | Compilation failed on the contest platform |
| V36 | Compilation repaired, but score regressed |
| V53 | 911.624 on the judge |

The local experiments used synthetic inputs, the official local scorer and exhaustive comparisons for small cases. Those historical harnesses and input files are not included here, so the local numbers are reported observations rather than independently reproducible benchmarks.

## 8. why did local gains disappear on Codeforces?

The independent scorer was a useful sanity check. But agreement between two scorers doesn't tell us whether the generated inputs resemble the judge's distribution.

Late in the experiments, the generator was found to use about 0.22 dependencies per agent for most profiles. Estimates from another participant's measurements suggested closer to one per agent on many tests. Those estimates were not access to the hidden inputs. Still, changing the generator altered the relative performance of the variants.

![Dependency density comparison](assets/dependencies.svg)

More dependencies mean fewer legal moves, and a search tuned on sparse constraints may spend its time very differently on dense ones. A better experiment would stratify by dependency density, budget slack, position-window tightness and size, then hold out entire profiles instead of only changing random seeds.

I also tried a different way to look at the judge results: take the maximum score on each of the 25 judge tests across 16 available protocols and sum them. The historical analysis reported 913.149. Even this hypothetical oracle fell short of 915. It wasn't a deployable solver, and it wasn't an upper bound on the true optimum; it was a ceiling for that particular collection of recorded outputs. Combining the same ideas again was unlikely to be enough.

## 9. runtime and compilation

The solver targets 4.70 seconds internally. The recorded judge run peaked at 4718 ms and 22 MB. Test 20 took just 46 ms; most others used much more of the available search budget.

![Runtime of each recorded judge test](assets/runtime.svg)

The compilation limit was another constraint entirely. V32-V35 failed to compile on the contest platform. A local MinGW GCC 14.2 comparison reported 12.32 seconds for V33 and 4.45 seconds for V36, a reduction of about 64%. But V36 scored worse. Fixing compilation did not make the algorithm competitive again.

A worse experiment should never overwrite the best saved route or source file. The development log also warns that the final testing selection used the last positive submission; the captured leaderboard alone does not establish the final system-test result.

## 10. where it ended

The [25 recorded judge results](experiments/v31-judge.csv) sum to **912.1520110669** points. Every test in that protocol is marked OK. The captured ranking was 604/7341, not a verified final ranking after any later system tests.

Never got to 915. Next time I'd fix the benchmarks before tweaking more coefficients: save every source version, compare paired runs in alternating order, hold out entire input profiles and keep the judge logs.

## Source and notes

- [V31 C++23 source](solution.cpp) (recovered from the recorded 912.152 submission).
- [Judge results](experiments/v31-judge.csv) and [version history](experiments/version-history.csv).
- [Problem statement](https://codeforces.com/contest/2291/problem/A), [standings](https://codeforces.com/contest/2291/standings), [captured standings count](assets/standings-count.png).
- Build: `g++ -std=c++23 -O2 solution.cpp -o solver`. The source was syntax-checked with GCC when packaging this writeup; the original judge inputs are not included.
- AI assistance: ChatGPT generated and revised substantial parts of the solver. The development log also records attempts to use Claude for independent review and external participant discussions. Exact external article URLs and the full Claude exchange were not recovered, so no specific algorithm is attributed to those sources here. Contest permission for AI and third-party code should be independently checked before public redistribution of the source.

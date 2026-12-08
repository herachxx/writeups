# Kotlin Heroes: Practice 15

A walkthrough of problems A through H in Kotlin. By [herachxx](https://codeforces.com/profile/herachxx).

Gimme a 2 by 10 banknote and a 6 by 6 one. Which one is harder to fit in a wallet? Depends on the wallet. That's the detail that made F click for me. I like working through a tiny input like that before I touch the keyboard, so these are the examples I'd give a friend working through Practice 15 with me.

[Practice round on Codeforces](https://codeforces.com/contest/2286) · [Download the PDF](docs/Kotlin_Heroes_Practice_15.pdf)

## Jump to a problem

| Problem | My approach | Source |
| --- | --- | --- |
| [A. Minutes Before the New Year](#a-minutes-before-the-new-year) | Counting minutes | [A.kt](solutions/A.kt) |
| [B. Diverse Strings](#b-diverse-strings) | A 26-bit letter mask | [B.kt](solutions/B.kt) |
| [C. Array Stabilization](#c-array-stabilization) | Tracking four extremes | [C.kt](solutions/C.kt) |
| [D. Berland Poker](#d-berland-poker) | Splitting jokers evenly | [D.kt](solutions/D.kt) |
| [E. Accordion](#e-accordion) | A one-pass string scan | [E.kt](solutions/E.kt) |
| [F. Polycarp's New Job](#f-polycarps-new-job) | Two running maxima | [F.kt](solutions/F.kt) |
| [G. Cover it!](#g-cover-it) | Even and odd BFS levels | [G.kt](solutions/G.kt) |
| [H. N Problems During K Days](#h-n-problems-during-k-days) | Building an exact sum | [H.kt](solutions/H.kt) |

Each listing is a standalone program. Expand **Full Kotlin solution** inside a problem when you're ready for the code.

## A. Minutes Before the New Year

[Problem statement](https://codeforces.com/contest/2286/problem/A) · [A.kt](solutions/A.kt)

It's December 31. For each clock reading, I get an hour and a minute and I print how many minutes are left until the next midnight. The input skips midnight itself.

### Where does the countdown end?

I put both ends of the countdown on the same scale. Midnight at the end of today is minute `1440`. If the clock says `h` hours and `m` minutes, then `60 * h + m` minutes have already gone by.

At `22:47` I've used `22 * 60 + 47 = 1367` minutes. That leaves `1440 - 1367 = 73`. I can check that in my head too. It's 13 minutes to 23:00 and another 60 to midnight.

**Input**

```text
3
22 47
23 59
0 1
```

**Output**

```text
73
1
1439
```

### The last minute

At `23:59` exactly one minute is left. At `00:01` exactly one minute has passed. In each case, elapsed time plus the answer adds up to 1440, which is why the subtraction works for the whole day.

**Cost.** O(1) time per clock reading and O(1) extra space.

<details>
<summary>Full Kotlin solution</summary>

```kotlin
import java.util.StringTokenizer

fun main() {
    val input = System.`in`.bufferedReader()
    val output = System.out.bufferedWriter()
    repeat(input.readLine().trim().toInt()) {
        val time = StringTokenizer(input.readLine())
        val hour = time.nextToken().toInt()
        val minute = time.nextToken().toInt()
        output.write((24 * 60 - hour * 60 - minute).toString())
        output.newLine()
    }
    output.flush()
}
```

</details>

## B. Diverse Strings

[Problem statement](https://codeforces.com/contest/2286/problem/B) · [B.kt](solutions/B.kt)

The letters in a word can be scrambled. I print Yes if I could arrange them into one unbroken stretch of the alphabet, using each letter exactly once.

### How many letters fit between the ends?

Take `dbca`. My lowest letter is `a` and my highest is `d`. That span has four slots. Four different letters inside those four slots have to fill every one of them.

I keep the two ends and a 26-bit checklist in one integer. In Kotlin, `1 shl (letter - 'a')` picks a letter's bit. I use `and` to see if it's already on, then `or` to turn it on. A repeated letter gives me an immediate No. At the end I check `highest - lowest + 1 == word.length`.

**Input**

```text
5
dbca
abbd
abd
z
az
```

**Output**

```text
Yes
No
No
Yes
No
```

### Why both checks matter

In `abbd`, the span and the word both have length four. The second `b` has taken the place of `c`, so a span check alone would accept it. In `abd`, every letter is unique but the gap still shows up in the length. Even `z` works on its own, and `az` has a gap because the alphabet doesn't wrap.

**Cost.** O(L) time for a word of length L and O(1) extra space beyond the input word.

<details>
<summary>Full Kotlin solution</summary>

```kotlin
private fun isDiverse(word: String): Boolean {
    if (word.length > 26) return false

    var seen = 0
    var lowest = 'z'
    var highest = 'a'
    for (letter in word) {
        val bit = 1 shl (letter - 'a')
        if ((seen and bit) != 0) return false
        seen = seen or bit
        if (letter < lowest) lowest = letter
        if (letter > highest) highest = letter
    }
    return highest - lowest + 1 == word.length
}

fun main() {
    val input = System.`in`.bufferedReader()
    val output = System.out.bufferedWriter()
    repeat(input.readLine().trim().toInt()) {
        val word = input.readLine().trim()
        output.write(if (isDiverse(word)) "Yes" else "No")
        output.newLine()
    }
    output.flush()
}
```

</details>

## C. Array Stabilization

[Problem statement](https://codeforces.com/contest/2286/problem/C) · [C.kt](solutions/C.kt)

I have to delete exactly one array element. The score of what's left is its largest value minus its smallest. I want the lowest score I can get.

### Which deletion can move an endpoint?

Look at `2 2 5 8 10`. Deleting the 5 leaves the same endpoints. Deleting a 2 still leaves the other 2, so the score stays at 8. Deleting 10 moves the right endpoint down to 8. Now the score is `8 - 2 = 6`.

That gives me just two candidates. If I delete one smallest value, the score is `largest - secondSmallest`. If I delete one largest value, it's `secondLargest - smallest`. I keep all four numbers as I read and print the smaller score.

**Input**

```text
5
2 2 5 8 10
```

**Output**

```text
6
```

### A second copy counts

Deleting an interior value leaves the original range. Deleting an endpoint can only keep or shrink it, so one of those two choices is always optimal. I use `<=` and `>=` when updating the extremes because two equal values occupy two different positions. With two input elements, either deletion leaves one number and the answer is zero.

**Cost.** O(n) time and O(1) extra space. The input is read in one pass.

<details>
<summary>Full Kotlin solution</summary>

```kotlin
import java.io.StreamTokenizer

fun main() {
    val input = StreamTokenizer(System.`in`.bufferedReader())
    fun nextInt(): Int {
        input.nextToken()
        return input.nval.toInt()
    }

    val n = nextInt()
    var smallest = Int.MAX_VALUE
    var secondSmallest = Int.MAX_VALUE
    var largest = Int.MIN_VALUE
    var secondLargest = Int.MIN_VALUE

    repeat(n) {
        val value = nextInt()
        if (value <= smallest) {
            secondSmallest = smallest
            smallest = value
        } else if (value < secondSmallest) {
            secondSmallest = value
        }
        if (value >= largest) {
            secondLargest = largest
            largest = value
        } else if (value > secondLargest) {
            secondLargest = value
        }
    }
    println(minOf(largest - secondSmallest, secondLargest - smallest))
}
```

</details>

## D. Berland Poker

[Problem statement](https://codeforces.com/contest/2286/problem/D) · [D.kt](solutions/D.kt)

There are n cards, m jokers and k players with equal hand sizes. The winner scores the difference between the two highest joker counts. A tie for first scores zero. I want the biggest score any deal can produce.

### How small can I keep second place?

With 12 cards and 3 players, each hand holds 4 cards. Give me 7 jokers and I can give the winner 4. Now 3 jokers have to go into the other two hands. A split of 2 and 1 gives scores of `4 - 2 = 2` for the winner and zero for everyone else.

In general, I give the winner `min(m, n / k)` jokers. Each extra joker I can move into that hand helps the lead. If `r` jokers remain for `p = k - 1` opponents, at least one of them must hold the average rounded up. Spreading the jokers evenly achieves exactly that bound.

**Input**

```text
3
12 7 3
4 2 4
8 0 2
```

**Output**

```text
2
0
0
```

### The rounding in the code

For nonnegative integers, `(r + p - 1) / p` rounds the division up. In the second deal, two jokers occupy two different one-card hands. Both leaders have one, so the same formula gives zero. With no jokers, both counts are zero too.

**Cost.** O(1) time per deal and O(1) extra space.

<details>
<summary>Full Kotlin solution</summary>

```kotlin
import java.util.StringTokenizer

fun main() {
    val input = System.`in`.bufferedReader()
    val output = System.out.bufferedWriter()
    repeat(input.readLine().trim().toInt()) {
        val tokens = StringTokenizer(input.readLine())
        val cards = tokens.nextToken().toInt()
        val jokers = tokens.nextToken().toInt()
        val players = tokens.nextToken().toInt()

        val winner = minOf(jokers, cards / players)
        val others = players - 1
        val runnerUp = (jokers - winner + others - 1) / others
        output.write((winner - runnerUp).toString())
        output.newLine()
    }
    output.flush()
}
```

</details>

## E. Accordion

[Problem statement](https://codeforces.com/contest/2286/problem/E) · [E.kt](solutions/E.kt)

I can delete characters and keep the rest in their original order. I want the longest accordion I can leave behind. It needs an opening bracket, a colon, any number of vertical bars, a second colon and a closing bracket. If I can't build even `[::]`, I print -1.

### When do the bars actually count?

I'm gonna keep the first `[` and the first colon after it. Starting early leaves room for every bar a later start could use. I set `bars` to -1 while I wait for that colon, then to zero when I find it.

I count every bar from here on. At each later colon I save `bars + 4` for the bars, two brackets and two colons. A `]` completes the saved length. Bars after the saved colon need another colon before they can count.

**Input**

```text
[a:|:||]x:]
```

**Output**

```text
7
```

| Event | What I can keep |
| --- | --- |
| First colon | Open the bar count at 0. |
| Second colon | 1 bar seen. Save length 5. |
| First closing bracket | Length 5 is complete. Two later bars still need a right colon. |
| Third colon, then final bracket | 3 bars now qualify. Finish `[:\|\|\|:]` of length 7. |

### Why the last saved length is enough

Every new right colon sees at least as many bars as the one before it. That's why replacing the saved length is safe. `[::]` returns 4. `[:|]` only has one colon, so it returns -1.

**Cost.** O(L) time for L characters and O(1) extra space, including a fixed-size input buffer.

<details>
<summary>Full Kotlin solution</summary>

```kotlin
fun main() {
    val input = System.`in`.buffered()
    var hasOpeningBracket = false
    var bars = -1
    var lengthAtClosingColon = -1
    var best = -1

    while (true) {
        val byte = input.read()
        if (byte == -1 || byte == '\n'.code) break
        when (byte.toChar()) {
            '[' -> hasOpeningBracket = true
            ':' -> {
                if (bars >= 0) {
                    lengthAtClosingColon = bars + 4
                } else if (hasOpeningBracket) {
                    bars = 0
                }
            }
            '|' -> if (bars >= 0) bars++
            ']' -> best = lengthAtClosingColon
        }
    }
    println(best)
}
```

</details>

## F. Polycarp's New Job

[Problem statement](https://codeforces.com/contest/2286/problem/F) · [F.kt](solutions/F.kt)

Every + operation adds a rectangular banknote. Every ? asks whether all notes earned so far can fit in a wallet of the given dimensions. I can rotate each note and stack them on top of each other.

### Which note is the biggest?

Try a `2 x 10` note and a `6 x 6` note. A `7 x 9` wallet has room for the square, but its long side is too short for the 10. Flip the problem around with a `10 x 5` wallet. The skinny note fits and the square sticks out.

For each rectangle I call its smaller dimension the short side and its larger one the long side. On `+` I update the greatest short side and the greatest long side I've seen. On `?` I sort the wallet's two sides the same way and check that it reaches both maxima.

![A 10 by 2 note sticks out of a 9 by 7 wallet along its long side. A 6 by 6 note sticks out of a 10 by 5 wallet along its short side.](docs/wallet-fit.svg)

**Input**

```text
6
+ 2 10
+ 6 6
? 7 9
? 10 5
? 10 6
? 6 10
```

**Output**

```text
NO
NO
YES
YES
```

### The two limits can come from different notes

Here the square sets the short-side limit at 6, and the skinny note sets the long-side limit at 10. A wallet meeting both limits fits each note in a suitable orientation. If either limit fails, the note that set it gives me a counterexample. Stacking makes area and the number of notes irrelevant.

The two counters are the entire stored history. Most of the extra lines in this Kotlin file read the input. `nextSymbol()` skips whitespace, while `nextInt()` builds a dimension one digit at a time. That keeps the loop cheap across 500,000 operations.

**Cost.** O(1) time per operation, O(q) for q operations, and O(1) extra space.

<details>
<summary>Full Kotlin solution</summary>

```kotlin
private class FastInput {
    private val input = System.`in`.buffered(65536)

    fun nextSymbol(): Int {
        var byte = input.read()
        while (byte in 0..32) byte = input.read()
        return byte
    }

    fun nextInt(): Int {
        var byte = nextSymbol()
        var value = 0
        while (byte in '0'.code..'9'.code) {
            value = value * 10 + (byte - '0'.code)
            byte = input.read()
        }
        return value
    }
}

fun main() {
    val input = FastInput()
    val output = System.out.bufferedWriter()
    var maxShort = 0
    var maxLong = 0

    repeat(input.nextInt()) {
        val operation = input.nextSymbol()
        val x = input.nextInt()
        val y = input.nextInt()
        val short = minOf(x, y)
        val long = maxOf(x, y)

        if (operation == '+'.code) {
            maxShort = maxOf(maxShort, short)
            maxLong = maxOf(maxLong, long)
        } else {
            output.write(if (short >= maxShort && long >= maxLong) "YES" else "NO")
            output.newLine()
        }
    }
    output.flush()
}
```

</details>

## G. Cover it!

[Problem statement](https://codeforces.com/contest/2286/problem/G) · [G.kt](solutions/G.kt)

In a connected undirected graph, I can choose at most half the vertices, rounded down. Every vertex I leave out needs at least one chosen neighbor. Any set that meets those two conditions is a valid answer.

### What if I take every other level?

I start a breadth-first search (BFS) at vertex 1. The root is at level 0, its neighbors are at level 1, and the next new neighbors are at level 2. When I first reach a vertex, I put it in the opposite parity group from the vertex that found it. Parity just means even or odd.

I count the two groups and take the smaller one. In the example, my levels are `{1}`, `{2, 3}`, `{4}`, `{5}`. I take the even group, `{1, 4}`. Vertex 2 touches 1, vertex 3 touches both picks, and vertex 5 touches 4.

```mermaid
flowchart LR
    v1(("1")) --- v2(("2"))
    v1 --- v3(("3"))
    v2 --- v3
    v3 --- v4(("4"))
    v4 --- v5(("5"))
    classDef selected fill:#ede7fa,stroke:#593893,stroke-width:3px,color:#251742
    class v1,v4 selected
```

I pick vertices **1** and **4** in this graph.

**Input**

```text
1
5 5
1 2
1 3
2 3
3 4
4 5
```

**Output**

```text
2
1 4
```

### What about the triangle?

The edge between 2 and 3 joins vertices on the same level. That's fine. All I need is the tree edge through which each non-root vertex was first reached. Its parent is in the other group, so every unchosen non-root vertex has a chosen parent. If the root is unchosen, it has a chosen child because the graph is connected and has at least two vertices.

The two group sizes add up to n, so the smaller one always has at most `floor(n / 2)` vertices. I can stop there even if someone finds a smaller valid set.

I store each undirected edge twice. `head[u]` points to the first edge to inspect, `to[edge]` gives the neighbor, and `next[edge]` moves along the list. The queue and these edge lists are integer arrays. A parity of -1 marks a vertex I haven't visited.

**Cost.** O(n + m) time and O(n + m) extra space per graph, for n vertices and m edges.

<details>
<summary>Full Kotlin solution</summary>

```kotlin
fun main() {
    val input = System.`in`.buffered(65536)
    val output = System.out.bufferedWriter()
    fun nextInt(): Int {
        var byte = input.read()
        while (byte in 0..32) byte = input.read()
        var value = 0
        while (byte in '0'.code..'9'.code) {
            value = value * 10 + (byte - '0'.code)
            byte = input.read()
        }
        return value
    }

    repeat(nextInt()) {
        val n = nextInt()
        val m = nextInt()
        val head = IntArray(n + 1) { -1 }
        val to = IntArray(2 * m)
        val next = IntArray(2 * m)
        repeat(m) { i ->
            val u = nextInt()
            val v = nextInt()
            val edge = 2 * i
            to[edge] = v
            next[edge] = head[u]
            head[u] = edge
            to[edge + 1] = u
            next[edge + 1] = head[v]
            head[v] = edge + 1
        }

        val parity = IntArray(n + 1) { -1 }
        val queue = IntArray(n)
        var front = 0
        var end = 1
        var evenCount = 1
        queue[0] = 1
        parity[1] = 0

        while (front < end) {
            val u = queue[front++]
            val childParity = 1 - parity[u]
            var edge = head[u]
            while (edge != -1) {
                val v = to[edge]
                if (parity[v] == -1) {
                    parity[v] = childParity
                    if (childParity == 0) evenCount++
                    queue[end++] = v
                }
                edge = next[edge]
            }
        }

        val chosen = if (evenCount <= n / 2) 0 else 1
        output.write(minOf(evenCount, n - evenCount).toString())
        output.newLine()
        var first = true
        for (v in 1..n) {
            if (parity[v] == chosen) {
                if (!first) output.write(" ")
                output.write(v.toString())
                first = false
            }
        }
        output.newLine()
    }
    output.flush()
}
```

</details>

## H. N Problems During K Days

[Problem statement](https://codeforces.com/contest/2286/problem/H) · [H.kt](solutions/H.kt)

I need a plan for exactly k days that adds up to n problems. Every day is positive. Tomorrow I have to solve more than today and at most twice as many. I print YES and one valid plan, or NO if no plan exists.

### Where do the extra five go?

I start with `1, 2, ..., k`. Strict growth forces every valid plan to have at least this sum, `T = k * (k + 1) / 2`. If n is smaller, I'm done. Otherwise I give every day `(n - T) / k` extra problems using integer division. That keeps neighboring days one apart.

Now there are `r = (n - T) % k` left, so r is smaller than k. For two or more days, I give `r / 2` to the second-to-last day and the rest to the last day. With just one day, r is zero and I print n.

For 26 problems in 6 days, the starting plan costs 21. Dumping all five extras on the last day would make the last jump `5 to 11`, which breaks the doubling rule. Splitting them as 2 and 3 gives `1 2 3 4 7 9`. It adds up to 26, and both new jumps work.

| Day | 1 | 2 | 3 | 4 | 5 | 6 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Starting plan | 1 | 2 | 3 | 4 | 5 | 6 |
| Extras | 0 | 0 | 0 | 0 | 2 | 3 |
| Final plan | 1 | 2 | 3 | 4 | 7 | 9 |

**Input**

```text
26 6
```

**Output**

```text
YES
1 2 3 4 7 9
```

### When does NO really mean impossible?

Only the final two jumps can change. The very last jump is either 1 or 2 because I split the remainder almost evenly. With k at least 4, the second-to-last day is at least 3, so either jump is allowed.

For the other jump, call the third-to-last day x. It starts at least as high as `k - 2`. The jump from x is `1 + floor(r / 2)`. Since r is at most `k - 1`, this jump is at most `k - 2` for every k of 4 or more. Adding at most x to x keeps the next day within double.

The small cases explain the two exceptions above the minimum. With two days, the last jump can fail only at `1 to 3`, and 4 has no other strictly increasing positive split. With three days, the first jump can fail only if the start is 1 and r is 2. That's n = 8. Starting at 2 would already cost at least 9, so the first two days are forced to be 1 and 2. The last can reach only 4, giving a total of at most 7.

The code checks those two jumps directly. I use a Kotlin `Long` for the minimum because at k = 100,000 the product in the triangular sum exceeds the range of an `Int`. On success I print each day as I go.

**Cost.** O(k) time to print a plan, O(1) time to reject an impossible input, and O(1) extra space.

<details>
<summary>Full Kotlin solution</summary>

```kotlin
import java.util.StringTokenizer

fun main() {
    val tokens = StringTokenizer(System.`in`.bufferedReader().readLine())
    val total = tokens.nextToken().toLong()
    val days = tokens.nextToken().toInt()
    val minimum = days.toLong() * (days + 1) / 2
    if (total < minimum) {
        println("NO")
        return
    }

    val surplus = total - minimum
    val first = 1 + surplus / days
    val remainder = surplus % days
    val penultimate = first + days - 2 + remainder / 2
    val last = first + days - 1 + (remainder + 1) / 2

    if ((days >= 2 && last > 2 * penultimate) ||
        (days >= 3 && penultimate > 2 * (first + days - 3))) {
        println("NO")
        return
    }

    val output = System.out.bufferedWriter()
    output.write("YES")
    output.newLine()
    for (i in 0 until days) {
        val value = when (i) {
            days - 1 -> last
            days - 2 -> penultimate
            else -> first + i
        }
        if (i > 0) output.write(" ")
        output.write(value.toString())
    }
    output.newLine()
    output.flush()
}
```

</details>

## Running one solution

With the Kotlin/JVM compiler and Java installed, I can run the graph example from the repository root.

```bash
kotlinc solutions/G.kt -include-runtime -d G.jar
java -jar G.jar
```

Paste the whole input block for G, including the first line. The program prints the number of chosen vertices and their labels. [Kotlin compiler instructions](https://kotlinlang.org/docs/command-line.html)

## What I checked

The eight listings compiled with Kotlin/JVM 1.9.24. For G and H, I checked the conditions on the output because several different answers can pass.

| Problem | Local check |
| --- | --- |
| A | All 1,439 clock readings allowed by the statement. |
| B | 4,506 words compared with a sorted-letter check, including every possible alphabet interval in shuffled order. |
| C | 5,556 arrays compared with trying every deletion, plus an array of 100,000 elements. |
| D | All possible joker allocations for valid hand sizes up through 14 cards, plus full-size deck cases. |
| E | 5,960 short strings compared with trying every ordered set of four delimiter positions, plus a 500,000-character accordion. |
| F | 241 operation streams compared with checking each note in both orientations, plus 500,000 operations at the size limit. |
| G | All 771 connected labeled graphs on 2 to 5 vertices, 180 random graphs, plus cases with 200,000 edges or 200,000 graphs. |
| H | Every pair with n from 1 to 160 and k from 1 to 18, compared with all reachable sums. That's 2,880 pairs. |

All eight submissions for this practice set now show Accepted on Codeforces in Kotlin 2.2. [Codeforces submission for E](https://codeforces.com/contest/2286/submission/401317258)

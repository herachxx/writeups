# Kotlin heroes: practice 15

[Codeforces profile](https://codeforces.com/profile/herachxx)

[Practice round on Codeforces](https://codeforces.com/contest/2286)

## problems

| Problem | Used approach | Source |
| --- | --- | --- |
| [A. Minutes Before the New Year](#a-minutes-before-the-new-year) | Counting minutes | [A.kt](solutions/A.kt) |
| [B. Diverse Strings](#b-diverse-strings) | A 26-bit letter mask | [B.kt](solutions/B.kt) |
| [C. Array Stabilization](#c-array-stabilization) | Tracking four extremes | [C.kt](solutions/C.kt) |
| [D. Berland Poker](#d-berland-poker) | Splitting jokers evenly | [D.kt](solutions/D.kt) |
| [E. Accordion](#e-accordion) | A one-pass string scan | [E.kt](solutions/E.kt) |
| [F. Polycarp's New Job](#f-polycarps-new-job) | Two running maxima | [F.kt](solutions/F.kt) |
| [G. Cover it!](#g-cover-it) | Even and odd BFS levels | [G.kt](solutions/G.kt) |
| [H. N Problems During K Days](#h-n-problems-during-k-days) | Building an exact sum | [H.kt](solutions/H.kt) |

## A. Minutes Before the New Year

[Problem statement](https://codeforces.com/contest/2286/problem/A) | [A.kt](solutions/A.kt)

Midnight is `24:00`, or 1440 minutes from the start of the day. If it's `h:m` now, `60 * h + m` minutes have already passed. Subtract that from 1440.

For `22:47`, we get `1440 - (22 * 60 + 47) = 73`. At `23:59` there's only one minute left. No need to handle hours and minutes separately.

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

**Complexity:** O(1) time per clock reading and O(1) extra space.

<details>
<summary>Full Kotlin solution (A.kt)</summary>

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

[Open A.kt directly](solutions/A.kt)

## B. Diverse Strings

[Problem statement](https://codeforces.com/contest/2286/problem/B) | [B.kt](solutions/B.kt)

A string is diverse if its letters can be rearranged into a consecutive piece of the alphabet, with no repeats. Order doesn't matter: `dbca` is fine.

We could sort the string, but there are only 26 possible letters. Give each letter its own bit in an integer. `1 shl (letter - 'a')` makes that bit, and `seen and bit` tells us whether we've already encountered it. If so, return false. Otherwise, set it with `seen or bit`.

Now we know all letters are distinct. Keep the smallest and largest letters as we scan. There are exactly `highest - lowest + 1` slots between them, including both ends. If that equals the string length, every slot must be filled. If it's larger, there's a missing letter.

`abbd` fails the duplicate check; `abd` passes that check but fails the interval check (4 slots, 3 letters). A single letter always works.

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

**Complexity:** O(L) time for a word of length L and O(1) extra space beyond the input word.

<details>
<summary>Full Kotlin solution (B.kt)</summary>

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

[Open B.kt directly](solutions/B.kt)

## C. Array Stabilization

[Problem statement](https://codeforces.com/contest/2286/problem/C) | [C.kt](solutions/C.kt)

We remove exactly one element and want the smallest possible difference between the remaining maximum and minimum.

Removing a middle element doesn't change either end, so there are only two useful candidates: remove one minimum or remove one maximum. After removing the minimum, the new range is `max - secondMin`. After removing the maximum, it's `secondMax - min`. Take the smaller one.

For `2 2 5 8 10`, removing a 2 leaves another 2, so the range stays 8. Removing 10 leaves `8 - 2 = 6`.

The second minimum isn't necessarily a different number! That's why the code uses `<=` and `>=` when updating the extremes. We only need four variables, not a sorted array.

**Input**

```text
5
2 2 5 8 10
```

**Output**

```text
6
```

**Complexity:** O(n) time and O(1) extra space. The input is read in one pass.

<details>
<summary>Full Kotlin solution (C.kt)</summary>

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

[Open C.kt directly](solutions/C.kt)

## D. Berland Poker

[Problem statement](https://codeforces.com/contest/2286/problem/D) | [D.kt](solutions/D.kt)

The score is the difference between the largest and second-largest joker counts. Each of the `k` players gets `n / k` cards.

First, give one player as many jokers as their hand can hold: `winner = min(m, n / k)`. Giving them fewer can't help: it leaves more jokers for their opponents.

Now distribute the remaining `r = m - winner` jokers among `k - 1` players. At least one of them must get `ceil(r / (k - 1))` jokers. Splitting them as evenly as possible achieves exactly that bound.

For 12 cards, 7 jokers and 3 players, each hand holds 4 cards. Give the winner 4 jokers, then split the other 3 as 2 and 1. The score is `4 - 2 = 2`.

Kotlin integer division rounds down, so use `(r + k - 2) / (k - 1)` to round up instead. If no jokers remain, this correctly gives zero.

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

**Complexity:** O(1) time per deal and O(1) extra space.

<details>
<summary>Full Kotlin solution (D.kt)</summary>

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

[Open D.kt directly](solutions/D.kt)

## E. Accordion

[Problem statement](https://codeforces.com/contest/2286/problem/E) | [E.kt](solutions/E.kt)

We want the longest subsequence shaped like `[ : ||| : ]` (without spaces). We can delete characters, but can't change their order.

Start with the earliest `[` and the earliest `:` after it. Starting later would only leave fewer bars to choose from. From that point on, count every `|`. Whenever another colon appears, save `bars + 4`: the bars plus the four required delimiters. A later `]` makes that saved length a valid answer.

For `[a:|:||]x:]`, the first closing bracket gives length 5. The two bars after the second colon don't count yet. But another colon appears later, followed by another bracket, so all three bars can be used and the answer becomes 7.

If we never get the four delimiters in the right order, `best` stays -1. The code doesn't need to store the string.

**Input**

```text
[a:|:||]x:]
```

**Output**

```text
7
```

**Complexity:** O(L) time for L characters and O(1) extra space, including a fixed-size input buffer.

<details>
<summary>Full Kotlin solution (E.kt)</summary>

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

[Open E.kt directly](solutions/E.kt)

## F. Polycarp's New Job

[Problem statement](https://codeforces.com/contest/2286/problem/F) | [F.kt](solutions/F.kt)

Forget area. We can rotate each note and stack the notes, so we only need enough room for the widest and tallest dimensions after rotation.

For each note, call its smaller side `short` and its larger side `long`. Do the same for the wallet. A note fits exactly when both its sorted dimensions fit inside the corresponding wallet dimensions. If that fails, rotating it the other way won't help.

Instead of checking every stored note on each query, keep `maxShort` and `maxLong`. On `+`, update both maxima. On `?`, compare both wallet dimensions with those maxima.

A `2 x 10` note and a `6 x 6` note need a wallet of at least `6 x 10`. A `7 x 9` wallet fails because of the long note; a `10 x 5` wallet fails because of the square one. Notice that the two maxima can come from different notes.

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

**Complexity:** O(1) time per operation, O(q) for q operations, and O(1) extra space.

<details>
<summary>Full Kotlin solution (F.kt)</summary>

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

[Open F.kt directly](solutions/F.kt)

## G. Cover it!

[Problem statement](https://codeforces.com/contest/2286/problem/G) | [G.kt](solutions/G.kt)

We need to pick at most half the vertices so that every unpicked vertex has a picked neighbor.

Run BFS from vertex 1. Put vertices at even distances in one group and vertices at odd distances in the other. Every non-root vertex has a BFS parent exactly one level closer to the root, so its parent is always in the opposite group.

That means either group works: if a vertex isn't picked, its parent is. The only exception to the parent argument is the root, but if it isn't picked, one of its neighbors at level 1 is. The graph is connected and has at least two vertices.

This doesn't require a bipartite graph. Edges between vertices at the same level (like the triangle below) are fine; we only need the BFS tree edges for the argument.

Pick whichever group is smaller. Their sizes add up to n, so the smaller one has at most `floor(n / 2)` vertices. In the code, `head`, `to` and `next` store adjacency lists in integer arrays, and `queue` avoids allocating objects during BFS.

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

**Complexity:** O(n + m) time and O(n + m) extra space per graph, for n vertices and m edges.

<details>
<summary>Full Kotlin solution (G.kt)</summary>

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

[Open G.kt directly](solutions/G.kt)

## H. N Problems During K Days

[Problem statement](https://codeforces.com/contest/2286/problem/H) | [H.kt](solutions/H.kt)

We need k positive daily counts adding up to n. Each day must be strictly larger than the previous one, but no more than twice as large.

The smallest possible sequence is `1, 2, ..., k`, with sum `k * (k + 1) / 2`. If n is smaller, stop. Otherwise, let `surplus` be the difference. Add `surplus / k` to every day. This keeps all the differences equal to 1 and leaves `r = surplus % k` extra problems.

Why not put all r on the last day? With n=26 and k=6, we would get `1 2 3 4 5 11`, and 11 is more than twice 5. Instead, add `r / 2` to the penultimate day and `(r + 1) / 2` to the last day. Now we get `1 2 3 4 7 9`. The sum is 26, and both changed jumps are legal.

Only the last two jumps can become invalid. For k >= 4, `r < k`, so the jump into the penultimate day is at most `1 + floor((k - 1) / 2) <= k - 2`. Its predecessor is at least k-2. The last jump is either 1 or 2 and also fits. For k=2 and k=3, check those jumps directly; the impossible sums above the minimum are 4 and 8 respectively. With k=1, the remainder is zero and the code simply prints n.

Use `Long` for the sum and counts to avoid integer overflow.

**Input**

```text
26 6
```

**Output**

```text
YES
1 2 3 4 7 9
```

**Complexity:** O(k) time to print a plan, O(1) time to reject an impossible input, and O(1) extra space.

<details>
<summary>Full Kotlin solution (H.kt)</summary>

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

[Open H.kt directly](solutions/H.kt)

## Running one solution

To run G locally, open this directory and use Kotlin/JVM:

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

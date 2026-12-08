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

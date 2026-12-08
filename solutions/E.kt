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

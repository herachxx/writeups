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

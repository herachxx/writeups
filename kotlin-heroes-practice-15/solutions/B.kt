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

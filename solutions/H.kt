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

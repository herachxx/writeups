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

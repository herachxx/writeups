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

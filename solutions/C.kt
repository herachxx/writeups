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

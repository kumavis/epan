def ack(m, n) :any {
    if (m == 0) {
        n + 1
    } else if (n == 0) {
        ack(m - 1, 1)
    } else {
        ack(m - 1, ack(m, n - 1))
    }
}

def n := <import:java.lang.Integer>.parseInt(interp.getArgs()[0])
println(ack(3, n))

def fib(n :int) :int {
    if (n < 2) { 1 } else { fib(n - 2) + fib(n - 1) }
}

def n := <import:java.lang.Integer>.parseInt(interp.getArgs()[0])
println(fib(n))

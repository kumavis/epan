def nestLoops(n :int) :int {
    var x := 0
    for a in 0..!n {
        for b in 0..!n {
            for c in 0..!n {
                for d in 0..!n {
                    for e in 0..!n {
                        for f in 0..!n {
                            x += 1
                        }
                    }
                }
            }
        }
    }
    x
}

def n := <import:java.lang.Integer>.parseInt(interp.getArgs()[0])
println(nestLoops(n))

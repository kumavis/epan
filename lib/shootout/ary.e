def n := <import:java.lang.Integer>.parseInt(interp.getArgs()[0])

def x := [].diverge()
def y := ([0] * n).diverge()

for i in 0..!n { x[i] := i + 1 }

for k in 0..!1000 {
    for j in (0..!n).descending() {
        y[j] := y[j] + x[j]
    }
}

println(`${y[0]} ${y[n-1]}`)

def n := <import:java.lang.Integer>.parseInt(interp.getArgs()[0])

def x := [].diverge()
def y := ([0] * n).diverge()

var i := 0
while (i < n) {
    x[i] := i; i += 1 
    x[i] := i; i += 1 
    x[i] := i; i += 1 
    x[i] := i; i += 1 
    x[i] := i; i += 1 

    x[i] := i; i += 1 
    x[i] := i; i += 1 
    x[i] := i; i += 1 
    x[i] := i; i += 1 
    x[i] := i; i += 1 
}

i := n - 1
while (i >= 0) {
    y[i] := x[i]; i -= 1
    y[i] := x[i]; i -= 1
    y[i] := x[i]; i -= 1
    y[i] := x[i]; i -= 1
    y[i] := x[i]; i -= 1

    y[i] := x[i]; i -= 1
    y[i] := x[i]; i -= 1
    y[i] := x[i]; i -= 1
    y[i] := x[i]; i -= 1
    y[i] := x[i]; i -= 1
}

println(y[n-1])

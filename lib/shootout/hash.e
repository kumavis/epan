def Integer := <import:java.lang.Integer>
def n := Integer.parseInt(interp.getArgs()[0])

def ht := [].asMap().diverge()
for i in 1..n {
    ht[Integer.toString(i, 16)] := i
}

var c := 0
for i in 1..n {
    if (ht.maps(Integer.toString(i, 10))) { 
        c += 1 
    }
}
println(c)

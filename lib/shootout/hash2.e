def Integer := <import:java.lang.Integer>
def n := Integer.parseInt(interp.getArgs()[0])

def hash1 := [].asMap().diverge()
for i in 0..!10000 {
    hash1[`foo_$i`] := i
}

def hash2 := [].asMap().diverge()
for i in 0..!n {
    for k => v in hash1 {
        try {
            hash2[k] := hash2[k] + v
        } catch XXX {
            hash2[k] := hash1[k]
        }
    }
}

println(hash1["foo_1"], " ", hash1["foo_9999"], " ", 
        hash2["foo_1"], " ", hash2["foo_9999"])

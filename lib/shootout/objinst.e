def makeToggle(self, var state) :any {
    def toggle {
        to value() :any    { state }
        to activate() :any { state := !state; self }
    }
}

def makeNthToggle(state, maxCount) :any {
    var counter := 0
    def nthToggle extends makeToggle(state) {
        to activate() :any {
            counter += 1
            if (counter >= maxCount) {
                super.activate()
                counter := 0
            }
            nthToggle
        }
    }
}

def Integer := <import:java.lang.Integer>
def n := Integer.parseInt(interp.getArgs()[0])

def toggle := makeToggle(true)
for i in 0..!5 { 
    println(toggle.activate().value()) 
}
for i in 0..!n {
    def toggle := makeToggle(true)
}
println()

def ntoggle1 := makeNthToggle(true, 3)
for i in 0..!8 { 
    println(ntoggle.activate().value())
}
for i in 0..!n {
    def toggle := makeNthToggle(true, 3)
}

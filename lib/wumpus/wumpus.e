def stdin := <file:/dev/stdin>.textReader()

def random := <unsafe:java.util.Random>()
def rng {
    to pickInt(n :int) :int {
	(random.nextDouble() * n).truncate()
    }
    to pickElement(list :any[]) :any {
	list[rng.pickInt(list.size())]
    }
}

<import:wumpus/wumpus>(stdin, stdout, rng)

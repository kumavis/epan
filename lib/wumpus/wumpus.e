def show(x) :any { x.__getAllegedType().show() }

def stdin := <file:/dev/stdin>.textReader()
def prng := <unsafe:java.util.Random>()

<import:wumpus/wumpus>(stdin, stdout, prng)

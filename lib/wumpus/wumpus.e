def show(x) :any { x.__getAllegedType().show() }
def stdin := <file:/dev/stdin>.textReader()

# def [wumpus, makeCave] := <import:wumpus>
<import:wumpus/wumpus>(stdin, stdout)

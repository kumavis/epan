def wc(file) :any {
    var nlines := 0
    var nwords := 0
    var nchars := 0
    for line in file.readLines() {
        nlines += 1
        nchars += line.size()
        # TODO
    }
}

def [nlines, nwords, nchars] := wc(FIXME)
println(`$nlines $nwords $nchars`)

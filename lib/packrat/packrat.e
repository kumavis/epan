# Copyright 2004 Darius Bacon under the terms of the MIT X license
# found at http://www.opensource.org/licenses/mit-license.html

# This is about the simplest possible version of packrat parsing: we
# use combinators directly, there's no error reporting/recovery, and
# we only check that the input parses without trying to build a parse
# tree to return.  OTOH we do memoize it so parsing is always O(n).

# We also leave out the "lookahead" and "not" combinators -- they
# follow the same pattern, we just don't need them for this example.

# See http://www.pdos.lcs.mit.edu/~baford/packrat/thesis/
# for the theory.


# Basic parsing combinators.  
# 
# PE stands for Parsing Expression: anything built by these
# combinators.  Each PE takes a tail of a stream and looks for some
# pattern in the head of that stream.  It returns the tail after the
# pattern, if found, or null otherwise.  May add to the stream's memo
# table.
# 
# We represent a stream as a list of character/memo-table pairs.
# There's an extra sentinel element at the end that holds the memo
# table for nonterminals applied at the end of input.

# Match the empty string.
def empty(stream) :any {
    return stream
}

# Match one literal character, C, and advance past it on success.
def makeTerminal(c :char) :any {
    def terminal(stream) :any {
        if ([] != stream && c == stream[0][0]) {
            return stream(1, stream.size())
        } else {
            return null
        }
    }
    return terminal
}

# Match what PE1 matches, followed by PE2, and advance past both.
def makeSequence2(pe1, pe2) :any {
    def sequence2(stream) :any {
        def stream2 := pe1(stream)
        return if (null != stream2) { pe2(stream2) } else { null }
    }
    return sequence2
}

# Match what PE1 or PE2 matches, trying them in order; advance correspondingly.
def makeChoice2(pe1, pe2) :any {
    def choice2(stream) :any {
        def stream2 := pe1(stream)
        return if (null != stream2) { stream2 } else { pe2(stream) }
    }
    return choice2
}

# Act like PE, but memoizing the result with the key NAME.
def makeNonterminal(name, pe) :any {
    def nonterminal(stream) :any {
        def memos := stream[0][1]
        if (memos.contains(name)) {
            return memos[name]
        } else {
            return memos[name] := pe(stream)
        }
    }
    return nonterminal
}


# Parsing

def makeStream(string) :any {
    def result := [].diverge()
    for c in string {
        result.push([c, [].asMap().diverge()])
    }
    result.push(["sentinel", [].asMap().diverge()])
    return result.snapshot()
}

def parse(pe, string) :any {
    pe(makeStream(string))
}

# Return true iff pe parses the whole input string.
def fullParse(pe, string) :boolean {
    def result := parse(pe, string)
    return null != result && 1 == result.size()
}


# Derived combinators for convenience

def seq(pes) :any {
    if ([] == pes) {
        return empty
    } else {
        return makeSequence2(pes[0], seq(pes(1, pes.size())))
    }
}

def choice(pes) :any {
    if (1 == pes.size()) {
        return pes[0]
    } else {
        return makeChoice2(pes[0], choice(pes(1, pes.size())))
    }
}

def oneOf(chars) :any {
    def pes := [].diverge()
    for c in chars {
        pes.push(makeTerminal(c))
    }
    return choice(pes.snapshot())
}


# Sample test case
# e ::= n | "(" e "+" e ")" | "(" e "-" e ")"
# n ::= d n | d
# d ::= "0" | "1" | "2" | "3" | "4" | "5" | "6" | "7" | "8" | "9"

def n
def d
def e := 
    makeNonterminal("e",
      choice([n,
              seq([oneOf("("), e, oneOf("+"), e, oneOf(")")]),
              seq([oneOf("("), e, oneOf("-"), e, oneOf(")")])]))
bind n := 
    makeNonterminal("n",
      choice([seq([d, n]),
              d]))
bind d := oneOf("0123456789")

def sampleInput := "(12-3)xyz"

def test() {
    # This succeeds with "xyz" as the unparsed leftover:
    println(parse(e, sampleInput))
    # This fails because there's a leftover ("xyz"):
    println(fullParse(e, sampleInput))
}

test()

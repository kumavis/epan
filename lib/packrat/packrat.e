# Copyright 2004 Darius Bacon under the terms of the MIT X license
# found at http://www.opensource.org/licenses/mit-license.html

# A basic implementation of packrat parsing: we use combinators
# directly instead of parsing a grammar sublanguage, there's no error
# reporting/recovery, and it's slow.  OTOH we do memoize it so parsing
# is always O(n).

# See http://www.pdos.lcs.mit.edu/~baford/packrat/thesis/
# for the theory.


# Parse-error info
# TODO: We probably should make an object instead.
# TODO: Actually use these in the parser.
# TODO: 'foo expected' messages

def nullError(stream, i) :any {
    return [i, [].asSet()]
}

def failAt(i, msg) :any {
    return [i, [msg].asSet()]
}

def joinErrors([i1, msgs1], [i2, msgs2]) :any {
    if (i1 < i2 || [].asSet() == msgs1) {
        return [i2, msgs2]
    } else if (i2 < i1 || [].asSet() == msgs2) {
        return [i1, msgs1]
    } else {
        return [i1, msgs1 | msgs2]
    }
}

def formatPosition(stream, i) :String {
    var line := 1
    var column := 1
    for j in 0..!i {
        if ('\n' == stream[j]) {
            line += 1
            column := 1
        } else {
            column += 1
        }
    }
    # TODO: show positions as filename:line:column 
    return `$line:$column`
}

def showError(stream, [i, msgs], out) :void {
    def pos := formatPosition(stream, i)
    if ([].asSet() == msgs) {
        out.println(`$i: Parse error`)
    } else {
        for msg in msgs {
            out.println(`$i: $msg`)
        }
    }
}


# Basic parsing combinators.  
# 
# PE stands for Parsing Expression: anything built by these
# combinators.  Each PE takes a stream and a position in the stream
# and looks for some pattern starting at that position.  It returns a
# pair of a parsed value and the index of the tail after the pattern,
# if found, or null otherwise.  May add to the stream's memo table.
# 
# We represent a stream as a list of character/memo-table pairs.
# There's an extra sentinel element at the end that holds the memo
# table for nonterminals applied at the end of input.
#
# I don't expect anyone to seriously write monadic-style parsers with
# 'then' and 'yield', just because the notation is so awkward in E
# (e.g. the example grammar below).  A real parser generator will
# probably work on grammars expressed in a DSL as quasiliterals, or
# else with a yacc-style interface.

# Match one literal character, C, and advance past it on success.
def makeTerminal(c :char) :any {
    def terminal(stream, i) :any {
        if (i < stream.size() && c == stream[i][0]) {
            return [c, i+1]
        } else {
            return null
        }
    }
    return terminal
}

# The monadic 'return' operator; since that's an E keyword we give it
# a different name.
def yield(result) :any {
    def yielder(stream, i) :any {
        return [result, i]
    }
    return yielder
}

# The monadic 'bind' operator, also renamed for the same reason.
def then(pe1, peFunc) :any {
    def monad(stream, i) :any {
        if (pe1(stream, i) =~ [result1, i1]) {
            return peFunc(result1)(stream, i1)
        } else {
            return null
        }
    }
    return monad
}

# Match what PE1 or PE2 matches, trying them in order; advance correspondingly.
def makeChoice2(pe1, pe2) :any {
    def choice2(stream, i) :any {
        def pair1 := pe1(stream, i)
        return if (null != pair1) { pair1 } else { pe2(stream, i) }
    }
    return choice2
}

# Act like PE, but memoizing the result with the key NAME.
def makeNonterminal(name, pe) :any {
    def nonterminal(stream, i) :any {
        def memos := stream[i][1]
        if (memos.contains(name)) {
            return memos[name]
        } else {
            return memos[name] := pe(stream, i)
        }
    }
    return nonterminal
}

# Match what PE matches and return the same result, but without
# advancing the input stream.
# TESTME
def makeLookahead(pe) :any {
    def lookahead(stream, i) :any {
        def pair1 := pe(stream, i)
        return if (null != pair1) { pair1 } else { null }
    }
    return lookahead
}

# Succeed when PE fails, and vice-versa.
# TESTME
def makeNot(pe) :any {
    def not(stream, i) :any {
        return if (null != pe(stream, i)) { null } else { [null, i] }
    }
    return not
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
    pe(makeStream(string), 0)
}

# Return true iff pe parses the whole input string.
def fullParse(pe, string) :boolean {
    if (parse(pe, string) =~ [result, i]) {
        return i == string.size()
    } else {
        return false
    }
}


# Derived combinators for convenience

# Match the empty string.
def empty := yield(null)

# Match what PE1 matches, followed by PE2, and advance past both.
def makeSequence2(pe1, pe2) :any {
    return then(pe1, def _(_) :any { return pe2 })
}

def seq(pes) :any {
    if ([] == pes) {
        return empty
    } else if (1 == pes.size()) {
        return pes[0]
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

def jlString := <import:java.lang.String>
def jlInteger := <import:java.lang.Integer>
def n
def d
def e := 
    makeNonterminal("e",
      choice([then(n, def _(n1) :any { return yield(jlInteger.valueOf(n1)) }),
              seq([oneOf("("),
                   then(e, def _(e1) :any {
                     return seq([oneOf("+"),
                       then(e, def _(e2) :any {
                         return then(oneOf(")"), def _(_) :any {
                           return yield(e1 + e2)
                         })
                       })])
                   })]),
              seq([oneOf("("),
                   then(e, def _(e1) :any {
                     return seq([oneOf("-"),
                       then(e, def _(e2) :any {
                         return then(oneOf(")"), def _(_) :any {
                           return yield(e1 - e2)
                         })
                       })])
                   })])]))
bind n := 
    makeNonterminal("n",
      choice([then(d, def _(d1) :any { 
                return then(n, def _(n1) :any { 
                  return yield(d1 + n1)
                })
              }),
              d]))
bind d := 
    then(oneOf("0123456789"), 
         def _(c) :any { return yield(jlString.valueOf([c], 0, 1)) })

def test() {
    def sampleInput := "(12-3)xyz"
    # This succeeds with 9 as the result and "xyz" as the unparsed leftover:
    println(parse(e, sampleInput))
    # This fails because there's a leftover ("xyz"):
    println(fullParse(e, sampleInput))
    # This succeeds:
    println(fullParse(e, "(12-3)"))
}

test()

# Copyright 2004 Darius Bacon under the terms of the MIT X license
# found at http://www.opensource.org/licenses/mit-license.html

# A basic implementation of packrat parsing: we use combinators
# directly instead of parsing a grammar sublanguage, error reporting
# is very crude, there's no error recovery, and it's slow.

# See http://www.pdos.lcs.mit.edu/~baford/packrat/thesis/
# for the theory.


# Parse-error info
# TODO: Consolidate 'foo expected' messages

def makeParseError(position, complaints) :any {
    def parseError {
        to getPosition()   :any { return position }
        to getComplaints() :any { return complaints }

        # Return a parse error combining this error and otherError,
        # picking the most relevant info out of both.
        to join(otherError) :any {
            def otherPos := otherError.getPosition()
            def otherPlaints := otherError.getComplaints()
            if (position < otherPos || [].asSet() == complaints) {
                return otherError
            } else if (otherPos < position || [].asSet() == otherPlaints) {
                return parseError
            } else {
                return makeParseError(position, complaints | otherPlaints)
	    }
	}

        # Write error messages to 'out', assuming this parse error was
        # created while attempting to parse 'stream'.  (We pass the 
        # stream in here rather than in the constructor for the sake of
        # efficiency -- many more parse-error objects are created than
        # printed.)
        to complain(stream, out) :void {
	    def pos := parseError.showPosition(stream)
	    if ([].asSet() == complaints) {
		out.println(`$pos: Parse error`)
	    } else {
		for msg in complaints {
		    out.println(`$pos: $msg`)
		}
	    }
        }

        to showPosition(stream) :String {
	    var line := 1
	    var column := 1
	    for j in 0..!position {
		if ('\n' == stream[j]) {
		    line += 1
		    column := 1
		} else {
		    column += 1
		}
	    }
	    return `$line:$column`
        }
    }
    return parseError
}

def succeedAt(position) :any {
    return makeParseError(position, [].asSet())
}

def failAt(position, complaint) :any {
    return makeParseError(position, [complaint].asSet())
}


# Basic parsing combinators.  
# 
# PE stands for Parsing Expression: anything built by these
# combinators.  Each PE takes a stream and a position in the stream
# and looks for some pattern starting at that position.  It returns a
# tuple [value, position, errors] with the parsed value and the index
# of the tail after the pattern, if found; or value and position are
# null otherwise.  May add to the stream's memo table.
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

def fail(failure) :any {
    return [null, null, failure]
}

# Match one literal character, C, and advance past it on success.
def makeTerminal(c :char) :any {
    def terminal(stream, i) :any {
        if (i < stream.size() && c == stream[i][0]) {
            return [c, i+1, succeedAt(i)]
        } else {
            return fail(failAt(i, `Expected $c`))
        }
    }
    return terminal
}

# The monadic 'return' operator; since that's an E keyword we give it
# a different name.
def yield(result) :any {
    def yielder(stream, i) :any {
        return [result, i, succeedAt(i)]
    }
    return yielder
}

# The monadic 'bind' operator, also renamed for the same reason.
def then(pe1, peFunc) :any {
    def monad(stream, i) :any {
        def [result1, i1, err1] := pe1(stream, i)
        if (null != i1) {
            def [result2, i2, err2] := peFunc(result1)(stream, i1)
            if (null != i2) {
                return [result2, i2, err1.join(err2)]
            } else {
                return fail(err1.join(err2))
            }
        } else {
            return fail(err1)
        }
    }
    return monad
}

# Match what PE1 or PE2 matches, trying them in order; advance correspondingly.
def makeChoice2(pe1, pe2) :any {
    def choice2(stream, i) :any {
        def [result1, i1, err1] := pe1(stream, i)
        if (null != i1) {
            return [result1, i1, err1]
        } else {
            def [result2, i2, err2] := pe2(stream, i)
            if (null != i2) {
                return [result2, i2, err1.join(err2)]
            } else {
                return fail(err1.join(err2))
            }
        }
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
# consuming any input.
# TESTME
def makeLookahead(pe) :any {
    def lookahead(stream, i) :any {
        def [result1, i1, err1] := pe(stream, i)
        if (null != i1) {
            return [result1, i, err1]
        } else {
            return [null, null, err1]
        }
    }
    return lookahead
}

# Succeed (without consuming input) when PE fails, and vice-versa.
# TESTME
def makeNot(pe) :any {
    def not(stream, i) :any {
        def [result1, i1, err1] := pe(stream, i)
        if (null != i1) {
            return [null, null, err1]
        } else {
            return [null, i, err1]
        }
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
    def [result1, i1, err1] := parse(pe, string)
    return null != i1 && i1 == string.size()
}

def showParse(pe, string, out) :void {
    def stream := makeStream(string)
    def [result1, i1, err1] := pe(stream, 0)
    if (null != i1) {
        out.println(`Success with result=$result1 and remainder=$i1`)
    } else {
        err1.complain(stream, out)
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
    showParse(e, sampleInput, stdout)     # Succeeds
    showParse(e, "(12-x)", stdout)        # Reports an error
}

test()

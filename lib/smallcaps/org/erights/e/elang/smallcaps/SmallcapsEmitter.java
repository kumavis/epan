package org.erights.e.elang.smallcaps;

// Copyright 2002 Combex, Inc. under the terms of the MIT X license
// found at http://www.opensource.org/licenses/mit-license.html ...............

import org.erights.e.elang.evm.EExpr;
import org.erights.e.elang.evm.EScript;
import org.erights.e.elib.base.SourceSpan;

import java.math.BigInteger;

/**
 * A code generator driven by abstract Smallcaps instructions.
 * <p>
 * Besides the obvious direct realization, a JVM code generator should
 * be feasible.
 *
 * @author Mark S. Miller
 * @author <a href="mailto:darius@accesscom.com">Darius Bacon</a>
 */
public interface SmallcapsEmitter {

    /**
     * Return a value representing the current position in the code
     * buffer.
     * <p>
     * This is *not* an address; it's an opaque value used as an argument to
     * emitJump(), etc.
     */
    int getLabel();

    /**
     * Record that `span' in source produced lowLabel..!highLabel.
     */
    void associateSourceLocation(int lowLabel, int highLabel, SourceSpan span);

    /**
     * Emit the header preceding the top of an allocation contour, such as a
     * top-level expression, a method head & body, or a matcher head & body.
     */
    void emitContourTop();

    // Each remaining emit method prepends one Smallcaps instruction
    // to the current instruction buffer.  The instructions should be
    // emitted from back to front.

    void emitDup();

    void emitPop();

    void emitSwap();

    void emitRot();

    void emitJump(int label);

    void emitBranch();

    void emitCall(String verb, int arity, boolean only);

    void emitSend(String verb, int arity, boolean only);

    void emitEjectorOnly(int label);

    void emitEjector(int label);

    void emitTry(int label);

    void emitUnwind(int label);

    void emitEndHandler();

    void emitInteger(BigInteger integer); // OP_WHOLE_NUM and OP_NEG_INT

    void emitFloat64(double float64);

    void emitChar(char chr);

    void emitString(String str);

    //    void emitTwine(Twine twine); XXX fill in
    void emitTrue();

    void emitFalse();

    void emitNull();

    void emitScope();

    // XXX fill in
    void emitObject(String docComment,
                    String optFQN,
                    EExpr[] auditors,
                    EScript eScript);

    void emitListPatt(int n);

    void emitCdrPatt(int n);

    void emitVariable(int operation, int addressingMode, int index);
    
    int OP_NOUN = SmallcapsOps.OP_NOUN;
    int OP_SLOT = SmallcapsOps.OP_SLOT;
    int OP_ASSIGN = SmallcapsOps.OP_ASSIGN;
    int OP_BIND = SmallcapsOps.OP_BIND;
    int OP_BIND_SLOT = SmallcapsOps.OP_BIND_SLOT;

    int ADDR_FRAME = SmallcapsOps.ADDR_FRAME;
    int ADDR_FRAME_SLOT = SmallcapsOps.ADDR_FRAME_SLOT;
    int ADDR_LOCAL = SmallcapsOps.ADDR_LOCAL;
    int ADDR_LOCAL_SLOT = SmallcapsOps.ADDR_LOCAL_SLOT;
    int ADDR_LITERAL = SmallcapsOps.ADDR_LITERAL;
    int ADDR_OUTER_SLOT = SmallcapsOps.ADDR_OUTER_SLOT;
}

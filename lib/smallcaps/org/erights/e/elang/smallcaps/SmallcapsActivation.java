package org.erights.e.elang.smallcaps;

// Copyright 2002 Combex, Inc. under the terms of the MIT X license
// found at http://www.opensource.org/licenses/mit-license.html ...............

import org.erights.e.develop.assertion.T;
import org.erights.e.elang.interp.GlobalLiterals;
import org.erights.e.elang.scope.EvalContext;
import org.erights.e.elib.base.ClassDesc;
import org.erights.e.elib.base.Ejector;
import org.erights.e.elib.prim.E;
import org.erights.e.elib.prim.Thrower;
import org.erights.e.elib.slot.FinalSlotMaker;
import org.erights.e.elib.slot.Slot;
import org.erights.e.elib.tables.EList;
import org.erights.e.elib.util.OneArgFunc;

import java.math.BigInteger;

/**
 * The state of one activation frame in a Smallcaps call stack.
 * <p>
 * XXX This is an incomplete, broken reference implementation -- fix me!
 *
 * XXX should make this package-protected so we can ensure it's called correctly
 * (then we can remove the clone() too).  any reason not to?
 *
 * @author Mark S. Miller
 * @author <a href="mailto:darius@accesscom.com">Darius Bacon</a>
 */
public class SmallcapsActivation implements SmallcapsOps {

    /**
     * Needed for list-pattern matching.
     */
    static private final ClassDesc EListGuard =
      ClassDesc.make(EList.class);

    /**
     * Needed for branching.
     */
    static private final ClassDesc BooleanGuard =
      ClassDesc.make(Boolean.TYPE);

    /**
     * The script to execute.
     */
    private final SmallcapsScript myScript;
    
    /**
     * The bytecode program to execute.  Redundantly fetched from myScript
     * for efficiency.
     */
    private final byte[] myCode;

    /**
     * Our execution's current offset within myCode.
     */
    private int myPC;

    /**
     * A stack of temporary operands.  Indices 0..myTOS are filled, and
     * the remaining elements are null.
     */
    private final Object[] myOperandStack;

    /**
     * The top index of the operand stack.
     */
    private int myTOS;

    /**
     * A stack of handlers.  Indices 0..myHandlerTOS are filled, the rest are null.
     */
    private final SmallcapsHandler[] myHandlerStack;

    /**
     * The top index of the handler stack.
     */
    private int myHandlerTOS;

    /**
     * The current context.
     */
    private final EvalContext myCtx;

    /**
     * Make an activation frame to run Smallcaps code starting at pc
     * using ctx.  These arguments must make sense together.
     */
    public SmallcapsActivation(SmallcapsScript script, int pc, EvalContext ctx) {
        myScript = script;
        myCode = script.getCode();
        myPC = pc;
        myOperandStack = new Object[readWholeInt()];
        myTOS = -1;
        myHandlerStack = new SmallcapsHandler[readWholeInt()];
        myHandlerTOS = -1;
        myCtx = ctx;
    }

    /**
     * Push onto the operand stack.
     */
    /*package*/ void push(Object operand) {
        myOperandStack[++myTOS] = operand;
    }

    /**
     * Pop and return the top of the operand stack.
     */
    private Object pop() {
        Object result = myOperandStack[myTOS];
        myOperandStack[myTOS] = null; // keep GC precise
        myTOS--;
        return result;
    }

    /**
     * @param operands
     */
    /*package*/ void pushN(Object[] operands) {
        System.arraycopy(operands, 0, 
                         myOperandStack, myTOS + 1, operands.length);
        myTOS += operands.length;
    }

    /**
     * Pop multiple operands.
     * 
     * @param n How many to pop
     * @return An n-element array of the popped elements, from bottom-most to
     *         top-most.
     */
    private Object[] popN(int n) {
        Object[] result = new Object[n];
        int i = myTOS - n + 1;
        System.arraycopy(myOperandStack, i, result, 0, n);
        for (; i <= myTOS; i++) {
            myOperandStack[i] = null; // keep GC precise
        }
        myTOS -= n;
        return result;
    }

    /**
     *
     * @param ejector
     */
    private void pushHandler(SmallcapsHandler handler) {
        myHandlerStack[++myHandlerTOS] = handler;
    }

    /**
     *
     * @param label
     */
    private void pushTryHandler(int label) {
        T.fail("XXX unimplemented");
    }

    /**
     *
     */
    private void popHandler() {
        myHandlerStack[myHandlerTOS] = null;
        myHandlerTOS--;
    }

    /**
     *
     * @return
     */
    private EscapeHandler makeEscapeHandler(Ejector ejector, 
                                             int label, 
                                             boolean only) {
        return new EscapeHandler(this, label, myTOS, ejector, only);
    }

    /**
     * @param label
     * @return
     */
    private SmallcapsHandler makeCatchHandler(int label) {
        return new CatchHandler(this, label, myTOS);
    }

    /**
     * Should only be called by the top handler.
     * 
     * @param pc
     * @param operandHeight
     */
    void eject(int pc, int operandHeight) {
        T.require(operandHeight <= myTOS, "BUG");
        while (operandHeight < myTOS) {
            pop();
        }
        myPC = pc;
    }

    private void handle(Throwable th) {
        while (0 <= myHandlerTOS) {
            if (myHandlerStack[myHandlerTOS].handle(th)) {
                popHandler();
                return;
            }
            popHandler();
        }
        throw E.asRTE(th);
    }

    /**
     * Handle the problem using the top handler on the handler stack.
     *
     * @param problem
     */
    private void raise(Object problem) {
        handle(E.asRTE(problem));
    }

    /**
     * Handle the problem using optEjector, if it's not null, or the top
     * handler on the handler stack if optEjector is null.
     * <p>
     * optEjector may include user-defined behavior. If optEjector returns
     * normally, then invoke the top handler on the handler stack to handle
     * this inappropriate return.
     *
     * @param optEjector
     * @param problem
     */
    private void raise(OneArgFunc optEjector, Object problem) {
        if (null == optEjector) {
            raise(problem);
        } else {
            try {
                optEjector.run(problem);
            } catch (Throwable th) {
                handle(th);
                return;
            }
            raise("An ejector returned instead of throwing");
        }
    }

    /**
     * 
     * @return
     */
    private EList coerceListOfLength(int n, 
                                     Object specimen, 
                                     OneArgFunc optEjector) {
        EList list;
        try {
            list = (EList)EListGuard.coerce(specimen, optEjector);
        } catch (Throwable th) {
            handle(th);
            return null;
        }
        int len = list.size();
        if (len != n) {
            handle(Thrower.toEject(optEjector,
                                   "a " + len +
                                   " size list doesn't match a " +
                                   n + " size list pattern"));
            return null;
        }
        return list;
    }

    /**
     * 
     * @return
     */
    private EList coerceListOfMinLength(int n, 
                                        Object specimen, 
                                        OneArgFunc optEjector) {
        EList list;
        try {
            list = (EList)EListGuard.coerce(specimen, optEjector);
        } catch (Throwable th) {
            handle(th);
            return null;
        }
        int len = list.size();
        if (len < n) {
            handle(Thrower.toEject(optEjector,
                                   "a " + len +
                                   " size list doesn't match a >= " +
                                   n + " size list pattern"));
            return null;
        }
        return list;
    }

    /**
     * @see SmallcapsEncoder#writeWholeNum(BigInteger)
     */
    private BigInteger readWholeNum() {
        BigInteger result = BigInteger.ZERO;
        while (true) {
            int byt = myCode[myPC++];
            if (0 == (byt & 0x80)) {
                return result.or(BigInteger.valueOf(byt));
            } else {
                result = result.or(BigInteger.valueOf(byt & 0x7F));
                result = result.shiftLeft(7);
            }
        }
    }

    /**
     * @see SmallcapsEncoder#writeWholeNum(int)
     */
    private int readWholeInt() {
        int result = 0;
        while (true) {
            int byt = myCode[myPC++];
            if (0 == (byt & 0x80)) {
                return result | byt;
            } else {
                result |= byt & 0x7F;

                // The high 7 bits must be zero, because they're about to fall
                // off. The next highest bit must be zero because otherwise
                // it'll turn the number negative.
                T.requireSI(0 == (result & 0xFF000000),
                            "Overflow at: ", myPC);
                result <<= 7;
            }
        }
    }

    /**
     * Read a PC-relative address.
     * @return The address.
     */
    private int readLabel() {
        int offset = readWholeInt();
        return myPC + offset;
    }

    /**
     * @see SmallcapsEncoder#writeString(String)
     */
    private String readString() {
        return myScript.getString(readWholeInt());
    }

    /**
     * @see SmallcapsEncoder#writeChar(char)
     */
    private char readChar() {
        int hi = 0xFF & myCode[myPC];
        int lo = 0xFF & myCode[myPC + 1];
        myPC += 2;
        return (char)((hi << 8) + lo);
    }

    /**
     * @see SmallcapsEncoder#writeFloat64(double)
     */
    private double readFloat64() {
        long bits = 0;
        for (int i = 0; i < 8; ++i) {
            bits = (bits << 8) | (0xFF & myCode[myPC + i]);
        }
        myPC += 8;
        return Double.longBitsToDouble(bits);
    }

    /**
     * Execute the procedure and yield its result.  The client must not call
     * this more than once.
     */
    public Object eval() {
        while (true) {
            switch (myCode[myPC++]) {

            case OP_DUP:
                // [x],[] => OP_DUP => [x, x],[]
                {
                    Object x = pop();
                    push(x);
                    push(x);
                    break;
                }

            case OP_POP:
                // [x],[] => OP_POP => [],[]
                {
                    pop();
                    break;
                }

            case OP_SWAP:
                // [x, y],[] => OP_SWAP => [y, x],[]
                {
                    Object y = pop();
                    Object x = pop();
                    push(y);
                    push(x);
                    break;
                }

            case OP_ROT:
                // [x, y, z],[] => OP_ROT => [y, z, x],[]
                {
                    Object z = pop();
                    Object y = pop();
                    Object x = pop();
                    push(y);
                    push(z);
                    push(x);
                    break;
                }

            case OP_UNDER_DUP:
                // [x, y],[] => OP_UNDER_DUP => [x, x, y],[]
                {
                    Object y = pop();
                    Object x = pop();
                    push(x);
                    push(x);
                    push(y);
                }

            case OP_RETURN:
                // [x],[] => OP_RETURN
                {
                    return pop();
                }

            case OP_JUMP:
                // [],[] => OP_JUMP(label) => [],[]
                {
                    myPC = readLabel();
                    break;
                }

            case OP_BRANCH:
                // [optEjector, flag],[] => OP_BRANCH => [],[]
                {
                    Object flag = pop();
                    OneArgFunc optEjector = (OneArgFunc)pop();
                    Ejector ej = new Ejector("op_branch");
                    Boolean bb;
                    try {
                        // This is a proper E coercion, and so may call user
                        // code.
                        bb = (Boolean)BooleanGuard.coerce(flag, ej);
                    } catch (Throwable th) {
                        if (ej.isMine(th)) {
                            raise(ej.result(th));
                        } else {
                            handle(th);
                        }
                        break;
                    } finally {
                        ej.disable();
                    }
                    if (! bb.booleanValue()) {
                        raise(optEjector, "not true");
                    }
                    break;
                }

            case OP_CALL_ONLY:
                // [recip, args...],[] => OP_CALL_ONLY(verb, arity) => [],[]
                {
                    String verb = readString();
                    int arity = readWholeInt();
                    Object[] args = popN(arity);
                    Object recip = pop();
                    try {
                        E.callAll(recip, verb, args);
                    } catch (Throwable th) {
                        handle(th);
                    }
                    break;
                }

            case OP_CALL:
                // [recip, args...],[] => OP_CALL(verb, arity) => [result],[]
                {
                    String verb = readString();
                    int arity = readWholeInt();
                    Object[] args = popN(arity);
                    Object recip = pop();
                    try {
                        Object result = E.callAll(recip, verb, args);
                        push(result);
                    } catch (Throwable th) {
                        handle(th);
                    }
                    break;
                }
            case OP_SEND_ONLY:
                // [recip, args...],[] => SEND_ONLY(verb, arity) => [],[]
                {
                    String verb = readString();
                    int arity = readWholeInt();
                    Object[] args = popN(arity);
                    Object recip = pop();
                    E.sendAllOnly(recip, verb, args);
                    break;
                }
            case OP_SEND:
                // [recip, args...],[] =>OP_SEND(verb, arity)=> [result],[]
                {
                    String verb = readString();
                    int arity = readWholeInt();
                    Object[] args = popN(arity);
                    Object recip = pop();
                    Object result = E.sendAll(recip, verb, args);
                    push(result);
                    break;
                }

            case OP_EJECTOR_ONLY:
                // [],[] => OP_EJECTOR_ONLY(label) => [ejector],[handler]
                {
                    int label = readLabel();
                    Ejector ejector = new Ejector("op_ejector_only");
                    pushHandler(makeEscapeHandler(ejector, label, true));
                    push(ejector);
                    break;
                }

            case OP_EJECTOR:
                // [],[] => OP_EJECTOR(label) => [ejector],[handler]
                {
                    int label = readLabel();
                    Ejector ejector = new Ejector("op_ejector");
                    pushHandler(makeEscapeHandler(ejector, label, false));
                    push(ejector);
                    break;
                }

            case OP_TRY:
                // [],[] => OP_TRY(label) => [],[handler]
                {
                    int label = readLabel();
                    pushHandler(makeCatchHandler(label));
                    break;
                }

            case OP_UNWIND:
                // [],[] => OP_UNWIND(label) => [],[handler]
                // [...],[...] => handler(arg) => [rethrower(arg)],[]
                // [...],[...] => handler.drop(pc) => [returner(pc)],[]
                {
                    int label = readLabel();
                    T.fail("XXX unimplemented OP_UNWIND");
                    break;
                }

            case OP_END_HANDLER:
                // [],[handler] => OP_END_HANDLER => [],[]
                {
                    myHandlerStack[myHandlerTOS].unwind();
                    popHandler();
                    break;
                }

            case OP_WHOLE_NUM:
                // [],[] => OP_WHOLE_NUM(wholeNum) => [wholeNum],[]
                {
                    push(readWholeNum());
                    break;
                }

            case OP_NEG_INT:
                // [],[] => OP_NEG_INT(wholeNum) => [-wholeNum],[]
                {
                    push(readWholeNum().negate());
                    break;
                }

            case OP_FLOAT64:
                // [],[] => OP_FLOAT64(float64) => [float64],[]
                {
                    push(new Double(readFloat64()));
                    break;
                }

            case OP_CHAR:
                // [],[] => OP_CHAR(chr) => [chr],[]
                {
                    push(new Character(readChar()));
                    break;
                }

            case OP_STRING:
                // [],[] => OP_STRING(str) => [str],[]
                {
                    push(readString());
                    break;
                }

            case OP_TWINE:
                // [],[] => OP_TWINE(twine) => [twine],[]
                {
                    T.fail("XXX Reserved instruction");
                    break;
                }

            case OP_TRUE:
                // [],[] => OP_TRUE => [true],[]
                {
                    push(Boolean.TRUE);
                    break;
                }

            case OP_FALSE:
                // [],[] => OP_FALSE => [false],[]
                {
                    push(Boolean.FALSE);
                    break;
                }

            case OP_NULL:
                // [],[] => OP_NULL => [null],[]
                {
                    push(null);
                    break;
                }

            case OP_SCOPE:
                // [],[] => OP_SCOPE => [scope],[]
                {
                    T.fail("XXX unimplemented OP_SCOPE");
                    break;
                }

            case OP_OBJECT:
                // [ivars..., auditors...],[]
                // => OP_OBJECT(<i>seeBelow</i>) => [object],[]
                {
                    int numFields = readWholeInt();
                    SmallcapsScript script = myScript.getScript(readWholeInt());
                    Object[] fields = popN(numFields);
                    SmallcapsObject so = 
                      new SmallcapsObject(fields, myCtx.outers(), script);
                    push(so);
                    break;
                }

            case OP_LIST_PATT:
                // [optEjector, specimen],[] => OP_LIST_PATT(n) =>
                // [optEjector, specimen[n-1], ... optEjector, specimen[0]],[]
                {
                    int n = readWholeInt();
                    Object specimen = pop();
                    OneArgFunc optEjector = (OneArgFunc)pop();
                    EList optList = coerceListOfLength(n, specimen, optEjector);
                    if (null == optList) {
                        break;
                    }
                    for (int i = n - 1; 0 <= i; i--) {
                        push(optEjector);
                        push(optList.get(i));
                    }
                    break;
                }

            case OP_LIST_PATT_ONLY:
                // [specimen],[] => OP_LIST_PATT_ONLY(n) =>
                // [specimen[n-1], ... specimen[0]],[]
                {
                    int n = readWholeInt();
                    Object specimen = pop();
                    EList optList = coerceListOfLength(n, specimen, null);
                    if (null == optList) {
                        break;
                    }
                    for (int i = n - 1; 0 <= i; i--) {
                        push(optList.get(i));
                    }
                    break;
                }

            case OP_CDR_PATT:
                // [optEjector, specimen],[] => OP_CDR_PATT(n) =>
                // [optEjector, specimen(n,specimen.size()),
                //  optEjector, specimen[n-1], ... optEjector, specimen[0]],[]
                {
                    int n = readWholeInt();
                    Object specimen = pop();
                    OneArgFunc optEjector = (OneArgFunc)pop();
                    EList optList = coerceListOfMinLength(n, specimen, optEjector);
                    if (null == optList) {
                        break;
                    }
                    push(optEjector);
                    push(optList.run(n, optList.size()));
                    for (int i = n - 1; 0 <= i; i--) {
                        push(optEjector);
                        push(optList.get(i));
                    }
                    break;
                }

            case OP_CDR_PATT_ONLY:
                // [specimen],[] => OP_CDR_PATT_ONLY(n) =>
                // [specimen(n,specimen.size()), specimen[n-1], ... specimen[0]],[]
                {
                    int n = readWholeInt();
                    Object specimen = pop();
                    EList optList = coerceListOfMinLength(n, specimen, null);
                    if (null == optList) {
                        break;
                    }
                    push(optList.run(n, optList.size()));
                    for (int i = n - 1; 0 <= i; i--) {
                        push(optList.get(i));
                    }
                    break;
                }


                // This is bloody tiresome.  We should have SLOT_VALUE and 
                // MAKE_SLOT opcodes instead, and let superinstructions
                // combine the common combos as an optimization later.
                // That would avoid the wastage of opcode space, too.
                
                // [],[] => (OP_NOUN+addrMode)(index) => [value],[]
            case OP_NOUN + ADDR_FRAME:
            case OP_SLOT + ADDR_FRAME_SLOT:
                {
                    push(myCtx.field(readWholeInt()));
                    break;
                }
            case OP_NOUN + ADDR_FRAME_SLOT:
                {
                    Slot slot = (Slot) myCtx.field(readWholeInt());
                    //XXX this can't invoke arbitrary code, can it?
                    //  and likewise on down
                    Object value = slot.getValue();
                    push(value);
                    break;
                }
            case OP_NOUN + ADDR_LOCAL:
            case OP_SLOT + ADDR_LOCAL_SLOT:
                {
                    push(myCtx.local(readWholeInt()));
                    break;
                }
            case OP_NOUN + ADDR_LOCAL_SLOT:
                {
                    Slot slot = (Slot) myCtx.local(readWholeInt());
                    Object value = slot.getValue();
                    push(value);
                    break;
                }
            case OP_NOUN + ADDR_LITERAL:
            case OP_SLOT + ADDR_LITERAL_SLOT:
                {
                    push(GlobalLiterals.THE_ONE.get(readWholeInt()));
                    break;
                }
            case OP_NOUN + ADDR_OUTER_SLOT:
                {
                    Slot slot = myCtx.outer(readWholeInt());
                    Object value = slot.getValue();
                    push(value);
                    break;
                }
            case OP_NOUN + ADDR_LITERAL_SLOT:
                {
                    Object slot = GlobalLiterals.THE_ONE.get(readWholeInt());
                    push(((Slot)slot).getValue());
                    break;
                }

                // [],[] => (OP_SLOT+addrMode)(index) => [slot],[]
            case OP_SLOT + ADDR_OUTER_SLOT:
                {
                    Slot slot = myCtx.outer(readWholeInt());
                    push(slot);
                    break;
                }
            case OP_SLOT + ADDR_FRAME:
                {
                    //XXX is it ok to cons a new slot each time?
                    Object value = myCtx.field(readWholeInt());
                    Slot slot = FinalSlotMaker.THE_ONE.makeSlot(value, null);
                    push(slot);
                    break;
                }
            case OP_SLOT + ADDR_LOCAL:
                {
                    //XXX is it ok to cons a new slot each time?
                    Object value = myCtx.local(readWholeInt());
                    Slot slot = FinalSlotMaker.THE_ONE.makeSlot(value, null);
                    push(slot);
                    break;
                }
            case OP_SLOT + ADDR_LITERAL:
                {
                    Object value = GlobalLiterals.THE_ONE.get(readWholeInt());
                    Slot slot = FinalSlotMaker.THE_ONE.makeSlot(value, null);
                    push(slot);
                    break;
                }

                // [rValue],[] => (OP_ASSIGN+addrMode)(index) => [],[]
            case OP_ASSIGN + ADDR_FRAME_SLOT:
                {
                    Slot slot = (Slot) myCtx.field(readWholeInt());
                    slot.setValue(pop());
                    break;
                }
            case OP_ASSIGN + ADDR_LOCAL_SLOT:
                {
                    Slot slot = (Slot) myCtx.local(readWholeInt());
                    slot.setValue(pop());
                    break;
                }
            case OP_ASSIGN + ADDR_OUTER_SLOT:
                {
                    Slot slot = myCtx.outer(readWholeInt());
                    slot.setValue(pop());
                    break;
                }
            case OP_ASSIGN + ADDR_FRAME:
            case OP_ASSIGN + ADDR_LOCAL:
            case OP_ASSIGN + ADDR_LITERAL:
            case OP_ASSIGN + ADDR_LITERAL_SLOT:
                {
                    T.fail("Invalid opcode");
                    break;
                }

                // [rValue],[] => (OP_BIND+addrMode)(index) => [],[]
            case OP_BIND + ADDR_FRAME:
            case OP_BIND_SLOT + ADDR_FRAME_SLOT:
                {
                    myCtx.initField(readWholeInt(), pop());
                    break;
                }
            case OP_BIND + ADDR_LOCAL:
            case OP_BIND_SLOT + ADDR_LOCAL_SLOT:
                {
                    myCtx.initLocal(readWholeInt(), pop());
                    break;
                }
            case OP_BIND + ADDR_OUTER_SLOT:
                {
                    int index = readWholeInt();
                    Slot slot = FinalSlotMaker.THE_ONE.makeSlot(pop(), null);
                    myCtx.initOuter(index, slot);
                    break;
                }
            case OP_BIND + ADDR_FRAME_SLOT:
            case OP_BIND + ADDR_LOCAL_SLOT:
            case OP_BIND + ADDR_LITERAL:
            case OP_BIND + ADDR_LITERAL_SLOT:
                {
                    T.fail("XXX unimplemented OP_BIND");
                    break;
                }

                // [rValue],[] => (OP_BIND_SLOT+addrMode)(index) => [],[]
            case OP_BIND_SLOT + ADDR_OUTER_SLOT:
                {
                    int index = readWholeInt();
                    Slot slot = (Slot) pop();
                    myCtx.initOuter(index, slot);
                    break;
                }
            case OP_BIND_SLOT + ADDR_FRAME:
            case OP_BIND_SLOT + ADDR_LOCAL:
            case OP_BIND_SLOT + ADDR_LITERAL:
            case OP_BIND_SLOT + ADDR_LITERAL_SLOT:
                {
                    T.fail("XXX unimplemented OP_BIND_SLOT");
                    break;
                }

            default:
                T.fail("Unknown instruction");
            }
        }
    }
}

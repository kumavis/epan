package org.erights.e.elang.smallcaps;

// Copyright 2002 Combex, Inc. under the terms of the MIT X license
// found at http://www.opensource.org/licenses/mit-license.html ...............

import org.erights.e.develop.assertion.T;
import org.erights.e.elib.base.SourceSpan;
import org.erights.e.elib.tables.FlexList;
import org.erights.e.elib.tables.FlexMap;

import java.io.PrintStream;
import java.math.BigInteger;

/**
 * A code generator that just emits Smallcaps instructions directly.
 *
 * @author Mark S. Miller
 * @author <a href="mailto:darius@accesscom.com">Darius Bacon</a>
 */
public class SmallcapsEncoder implements SmallcapsOps, SmallcapsEmitter {

    /**
     * Encoded bytes in reverse order, with possible slop space at the array's end.
     * XXX if we stored them in forward order but pushing down from the top,
     * we could use System.arraycopy in writeBytes()
     */
    private byte[] myBuf;

    /**
     * How many bytes are encoded so far.
     */
    private int myCodeSize;

    private final FlexMap myStrings;
    
    private final FlexList myScripts;
    
    private final FlexList myMethods;
    
    /**
     * -1 if no matcher, else the matcher's label within myBuf.
     */
    private int myMatcherLabel;

    /**
     * The depth the operand stack will have at runtime just before the 
     * most-recently-emitted instruction executes.
     */
    private int myNumOperands;
    
    /**
     * The maximum depth of the operand stack in code emitted so far.
     */
    private int myMaxOperands;
    
    /**
     * The depth the handler stack will have at runtime just before the 
     * most-recently-emitted instruction executes.
     */
    private int myNumHandlers;
    
    /**
     * The maximum depth of the handler stack in code emitted so far.
     */
    private int myMaxHandlers;

    /**
     * Make a new encoder, initially empty.
     */
    SmallcapsEncoder() {
        myBuf = new byte[128];
        myCodeSize = 0;
        myStrings = FlexMap.fromTypes(String.class, Integer.class);
        myScripts = FlexList.fromType(SmallcapsScript.class);
        myMethods = FlexList.fromType(SmallcapsMethod.class);
        myMatcherLabel = -1;
        myNumOperands = myMaxOperands = myNumHandlers = myMaxHandlers = 0;
 //       writeOpcode(OP_RETURN, -1, 0);
    }


    public void associateSourceLocation(int lowLabel,
                                        int highLabel,
                                        SourceSpan span) {
        // XXX stub
    }

    /**
     * Return a value representing the current position in the code
     * buffer.  This is *not* an address; it's an opaque value used
     * as an argument to emitJump(), etc.
     */
    public int getLabel() {
        return myCodeSize;
    }

    /**
     * @param label
     */
    private void writeLabel(int label) {
        writeWholeNum(myCodeSize - label);
    }

    /**
     * @see org.erights.e.elang.smallcaps.SmallcapsEmitter#getOperandHeight()
     */
    public int getOperandHeight() {
        return myNumOperands;
    }

    /**
     * @see org.erights.e.elang.smallcaps.SmallcapsEmitter#getHandlerHeight()
     */
    public int getHandlerHeight() {
        return myNumHandlers;
    }

    /**
     * @see org.erights.e.elang.smallcaps.SmallcapsEmitter#setHeights(int, int)
     */
    public void setHeights(int operandHeight, int handlerHeight) {
        myNumOperands = operandHeight;
        myNumHandlers = handlerHeight;
    }

    private static boolean verbose = false;
    private static PrintStream trace = System.out;
    
    public void emitContourTop() {
        if (verbose) trace.println("contourTop " + myMaxHandlers + " " + myMaxOperands);

        writeWholeNum(myMaxHandlers);
        writeWholeNum(myMaxOperands);

        // Reset for the next contour
        myNumOperands = myMaxOperands = myNumHandlers = myMaxHandlers = 0;
    }

    /**
     * @see org.erights.e.elang.smallcaps.SmallcapsEmitter#emitMethodHeader(java.lang.String, int)
     */
    public void emitMethodHeader(String verb, int arity) {
        T.require(myNumOperands == arity, "Compile-time stack mismatch");
        emitContourTop();
        myMethods.push(new SmallcapsMethod(verb, arity, myCodeSize));
    }

    /**
     * @see org.erights.e.elang.smallcaps.SmallcapsEmitter#emitMatcherHeader()
     */
    public void emitMatcherHeader() {
        T.require(-1 == myMatcherLabel, "Multiple matchers defined");
        T.require(1 == myNumOperands, "Compile-time stack mismatch in matcher");
        emitContourTop();
        myMatcherLabel = myCodeSize;
    }

    /**
     * @see org.erights.e.elang.smallcaps.SmallcapsEmitter#emitReturn()
     */
    public void emitReturn() {
        if (verbose) trace.println("return");
        writeOpcode(OP_RETURN, -1, 0);
    }

    public void emitDup() {
        if (verbose) trace.println("dup");
        writeOpcode(OP_DUP, 1, 0);
    }

    public void emitPop() {
        if (verbose) trace.println("pop");
        writeOpcode(OP_POP, -1, 0);
    }

    public void emitSwap() {
        if (verbose) trace.println("swap");
        writeOpcode(OP_SWAP, 0, 0);
    }

    public void emitRot() {
        if (verbose) trace.println("rot");
        writeOpcode(OP_ROT, 0, 0);
    }

    /**
     * @see org.erights.e.elang.smallcaps.SmallcapsEmitter#emitUnderDup()
     */
    public void emitUnderDup() {
        if (verbose) trace.println("underdup");
        writeOpcode(OP_UNDER_DUP, -2 + 3, 0);
    }

    public void emitJump(int label) {
        if (verbose) trace.println("jump " + label);
        writeLabel(label);
        writeOpcode(OP_JUMP, 0, 0);
    }

    public void emitBranch() {
        if (verbose) trace.println("branch");
        writeOpcode(OP_BRANCH, -2, 0);
    }

    public void emitCall(String verb, int arity, boolean only) {
        if (only) {
            if (verbose) trace.println("call-only " + verb + "/" + arity);
            emitInvoke(OP_CALL_ONLY, verb, arity, 0);
        } else {
            if (verbose) trace.println("call " + verb + "/" + arity);
            emitInvoke(OP_CALL, verb, arity, 1);
        }
    }

    public void emitSend(String verb, int arity, boolean only) {
        if (only) {
            if (verbose) trace.println("send-only " + verb + "/" + arity);
            emitInvoke(OP_SEND_ONLY, verb, arity, 0);
        } else {
            if (verbose) trace.println("send " + verb + "/" + arity);
            emitInvoke(OP_SEND, verb, arity, 1);
        }
    }

    private void emitInvoke(int opcode, String verb, int arity, int pushed) {
        writeWholeNum(arity);
        writeString(verb);
        writeOpcode(opcode, -arity - 1 + pushed, 0);
    }

    public void emitEjectorOnly(int label) {
        if (verbose) trace.println("ejector-only " + label);
        writeLabel(label);
        writeOpcode(OP_EJECTOR_ONLY, 1, 1);
    }

    public void emitEjector(int label) {
        if (verbose) trace.println("ejector " + label);
        writeLabel(label);
        writeOpcode(OP_EJECTOR, 1, 1);
    }

    public void emitTry(int label) {
        if (verbose) trace.println("try " + label);
        writeLabel(label);
        writeOpcode(OP_TRY, 0, 1);
    }

    public void emitUnwind(int label) {
        if (verbose) trace.println("unwind " + label);
        writeLabel(label);
        writeOpcode(OP_UNWIND, 0, 1);
    }

    public void emitEndHandler() {
        if (verbose) trace.println("end-handler");
        writeOpcode(OP_END_HANDLER, 0, -1);
    }

    public void emitInteger(BigInteger num) {
        if (verbose) trace.println("integer " + num);
        if (num.signum() >= 0) {
            writeWholeNum(num);
            writeOpcode(OP_WHOLE_NUM, 1, 0);
        } else {
            writeWholeNum(num.negate());
            writeOpcode(OP_NEG_INT, 1, 0);
        }
    }

    public void emitFloat64(double float64) {
        if (verbose) trace.println("float64 " + float64);
        writeFloat64(float64);
        writeOpcode(OP_FLOAT64, 1, 0);
    }

    public void emitChar(char chr) {
        if (verbose) trace.println("char " + chr);
        writeChar(chr);
        writeOpcode(OP_CHAR, 1, 0);
    }

    public void emitString(String str) {
        if (verbose) trace.println("string \"" + str + "\"");
        writeString(str);
        writeOpcode(OP_STRING, 1, 0);
    }

    public void emitTrue() {
        if (verbose) trace.println("true");
        writeOpcode(OP_TRUE, 1, 0);
    }

    public void emitFalse() {
        if (verbose) trace.println("false");
        writeOpcode(OP_FALSE, 1, 0);
    }

    public void emitNull() {
        if (verbose) trace.println("null");
        writeOpcode(OP_NULL, 1, 0);
    }

    public void emitScope() {
        if (verbose) trace.println("scope");
        writeOpcode(OP_SCOPE, 1, 0);
    }

    public void emitObject(String docComment,
                           String optFQN,
                           SmallcapsScript script,
                           int numFields) {
        //XXX fill in
        int index = myScripts.size();
        myScripts.push(script);
        if (verbose) trace.println("object " + index + " " + numFields);
        writeWholeNum(index);
        writeWholeNum(numFields);
        writeOpcode(OP_OBJECT, -numFields + 1, 0);
    }


    /**
     * @see org.erights.e.elang.smallcaps.SmallcapsEmitter#emitListPatt(int, boolean)
     */
    public void emitListPatt(int n, boolean only) {
        writeWholeNum(n);
        if (only) {
            if (verbose) trace.println("list-patt-only " + n);
            writeOpcode(OP_LIST_PATT_ONLY, -1 + n, 0);
        } else {
            if (verbose) trace.println("list-patt " + n);
            writeOpcode(OP_LIST_PATT, -2 + 2 * n, 0);
        }
    }

    /**
     * @see org.erights.e.elang.smallcaps.SmallcapsEmitter#emitCdrPatt(int, boolean)
     */
    public void emitCdrPatt(int n, boolean only) {
        writeWholeNum(n);
        if (only) {
            if (verbose) trace.println("cdr-patt-only " + n);
            writeOpcode(OP_CDR_PATT_ONLY, -1 + (n + 1), 0);
        } else {
            if (verbose) trace.println("cdr-patt " + n);
            writeOpcode(OP_CDR_PATT, -2 + 2 * (n + 1), 0);
        }
    }

    public void emitVariable(int operation, int addressingMode, int index) {
        if (verbose) trace.println("variable " + operation + " " + addressingMode + " " + index);
        writeWholeNum(index);
        int stackDelta;
        switch (operation) {
            case SmallcapsOps.OP_SLOT:
            case SmallcapsOps.OP_NOUN:
                stackDelta = 1;
                break;
            case SmallcapsOps.OP_ASSIGN:
            case SmallcapsOps.OP_BIND:
            case SmallcapsOps.OP_BIND_SLOT:
                stackDelta = -1;
                break;
            default:
                T.fail("Unknown variable operation");
                throw new Error("Can't happen");  // to appease the compiler
        }
        writeOpcode(operation + addressingMode, stackDelta, 0);
    }

    SmallcapsScript getScript() {
        //XXX resolve method/matcher labels 
        return new SmallcapsScript((String[]) myStrings.sortValues().getKeys(), 
                                   myScripts.snapshot(), 
                                   myMethods.snapshot(),
                                   myMatcherLabel,
                                   copyBytes());
    }

    /**
     * Return an array of the encoded bytes, in forward order.
     */
    private byte[] copyBytes() {
        byte[] result = new byte[myCodeSize];
        int r = 0;
        for (int i = myCodeSize - 1; 0 <= i; i--) {
            result[r++] = myBuf[i];
        }
        return result;
    }

    /**
     * Prepend a byte to the encoded output.
     */
    private void writeByte(int byt) {
        int oldLen = myBuf.length;
        if (myCodeSize >= oldLen) {
            byte[] newBuf = new byte[oldLen * 2];
            System.arraycopy(myBuf, 0, newBuf, 0, oldLen);
            myBuf = newBuf;
        }
        myBuf[myCodeSize++] = (byte)byt;
    }

    /**
     * Write an opcode and adjust the stack depths.
     * 
     * @param deltaOperands the change in operand-stack depth from before to after
     *        this instruction
     * @param deltaHandlers the change in handler-stack depth
     */
    private void writeOpcode(int opcode, int deltaOperands, int deltaHandlers) {
        writeByte(opcode);
        myNumOperands -= deltaOperands;
        T.require(0 <= myNumOperands, "Compile-time stack buggered");
        if (myNumOperands > myMaxOperands) {
            myMaxOperands = myNumOperands;
        }
        myNumHandlers -= deltaHandlers;
        T.require(0 <= myNumHandlers, "Compile-time handler stack buggered");
        if (myNumHandlers > myMaxHandlers) {
            myMaxHandlers = myNumHandlers;
        }
        if (verbose) trace.println("  depth = " + myNumOperands);
    }

    /**
     * Prepend bytes as a block.
     */
    private void writeBytes(byte[] bytes) {
        int oldLen = myBuf.length;
        int newNextByte = myCodeSize + bytes.length;
        if (newNextByte > oldLen) {
            byte[] newBuf = new byte[Math.max(newNextByte, oldLen * 2)];
            System.arraycopy(newBuf, 0, myBuf, 0, oldLen);
            myBuf = newBuf;
        }
        for (int i = bytes.length - 1; 0 <= i; i--) {
            myBuf[myCodeSize++] = bytes[i];
        }
    }

    /**
     * How many bytes are needed to represent the whole number wholeNum in
     * <a href=
     * "http://waterken.com/dev/Doc/doc-code/index.html#ExtensionNumber"
     * >Waterken Doc ExtensionNumber</a> format?
     */
    private static int numDocBytes(BigInteger wholeNum) {
        int signum = wholeNum.signum();
        T.require(signum >= 0,
                  "Non-negative integer expected: ", wholeNum);
        if (signum == 0) {
            return 1;
        }
        int numBits = wholeNum.bitLength();
        return (numBits + 6) / 7;
    }

    /**
     * Encode a whole number (a non-negative integer) using the <a href=
     * "http://waterken.com/dev/Doc/doc-code/index.html#ExtensionNumber"
     * >Waterken Doc ExtensionNumber</a> format, written using just enough
     * bytes.
     */
    private void writeWholeNum(BigInteger wholeNum) {
        writeWholeNum(wholeNum, numDocBytes(wholeNum));
    }

    /**
     * Encode a whole number (a non-negative integer) using the <a href=
     * "http://waterken.com/dev/Doc/doc-code/index.html#ExtensionNumber"
     * >Waterken Doc ExtensionNumber</a> format, zero-extended to fit into
     * numBytes bytes.
     * <p>
     * numBytes must be large enough, and therefore must be &gt;= 1 even if
     * wholeNum == 0. By "zero extended", we mean extended with leading 0x80
     * bytes, in keeping with the ExtensionNumber format.
     */
    private void writeWholeNum(BigInteger wholeNum, int numBytes) {
        int signum = wholeNum.signum();
        T.require(signum >= 0,
                  "Non-negative integer expected: ", wholeNum);
        T.require(numBytes >= numDocBytes(wholeNum),
                  "Can't fit ", wholeNum,
                  " into " + numBytes, " 7-bit bytes");

        //Just write the least significant 7 bits
        writeByte(wholeNum.intValue() & 0x7F);

        for (int i = 1; i < numBytes; ++i) {
            //it's not the least significant one, so shift, mask, and
            //or-in a high bit.
            int shifted = wholeNum.shiftRight(i * 7).intValue();
            writeByte((shifted & 0x7F) | 0x80);
        }
    }

    /**
     * Just like {@link #writeWholeNum(BigInteger)}, but when the argument
     * already fits in a Java <tt>int</tt>.
     */
    private void writeWholeNum(int wholeNum) {
        writeWholeNum(BigInteger.valueOf(wholeNum));
    }

    /**
     * Just like {@link #writeWholeNum(BigInteger, int)}, but when the
     * argument already fits in a Java <tt>int</tt>.
     */
    private void writeWholeNum(int wholeNum, int numBytes) {
        writeWholeNum(BigInteger.valueOf(wholeNum), numBytes);
    }

    /**
     * Write out a String of Unicode characters in UTF-8.
     */
    private void writeString(String str) {
        writeWholeNum(stringIndex(str));
    }

    /**
     * @param str
     * @return
     */
    private int stringIndex(String str) {
        Integer value = (Integer) myStrings.get(str, null);
        if (null == value) {
            int index = myStrings.size();
            myStrings.put(str, new Integer(index));
            return index;
        } else {
            return value.intValue();
        }
    }

    /**
     * Write out a unicode character as a high-order byte followed by a low
     * order byte.
     */
    private void writeChar(char c) {
        writeByte(c & 0xFF);
        writeByte((c >> 8) & 0xFF);
    }

    /**
     * Write out a float64 as 8 bytes according to {@link
     * Double#doubleToLongBits(double)}, written out most significant byte
     * first.
     */
    private void writeFloat64(double float64) {
        long bits = Double.doubleToLongBits(float64);
        for (int i = 0; i < 8; ++i) {
            writeByte((int)(bits >> (i * 8)) & 0xFF);
        }
    }
}

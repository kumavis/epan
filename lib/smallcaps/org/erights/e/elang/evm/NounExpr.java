package org.erights.e.elang.evm;

/*
The contents of this file are subject to the Electric Communities E Open
Source Code License Version 1.0 (the "License"); you may not use this file
except in compliance with the License. You may obtain a copy of the License
at http://www.communities.com/EL/.

Software distributed under the License is distributed on an "AS IS" basis,
WITHOUT WARRANTY OF ANY KIND, either express or implied. See the License for
the specific language governing rights and limitations under the License.

The Original Code is the Distributed E Language Implementation, released
July 20, 1998.

The Initial Developer of the Original Code is Electric Communities.
Copyright (C) 1998 Electric Communities. All Rights Reserved.

Contributor(s): ______________________________________.
*/

import org.erights.e.develop.assertion.T;
import org.erights.e.elang.scope.EvalContext;
import org.erights.e.elang.smallcaps.SmallcapsEmitter;
import org.erights.e.elang.visitors.ETreeVisitor;
import org.erights.e.elib.base.SourceSpan;
import org.erights.e.elib.oldeio.TextWriter;
import org.erights.e.elib.ref.Ref;
import org.erights.e.elib.slot.FinalSlotMaker;
import org.erights.e.elib.slot.Slot;
import org.erights.e.elib.tables.ConstList;
import org.erights.e.elib.tables.FlexList;
import org.erights.e.elib.tables.FlexMap;

import java.io.IOException;

/**
 * BNF: varName <p>
 *
 * Returns the value of the variable of this name in the current scope.
 *
 * @author Mark S. Miller
 * @author <a href="mailto:tribble@e-dean.com">E. Dean Tribble</a>
 */
public abstract class NounExpr extends AtomicExpr {

    /**
     *
     */
    private final String myName;

    /**
     *
     */
    NounExpr(SourceSpan optSpan, String name) {
        super(optSpan);
        myName = name;
    }

    /**
     * 'false' only if it's known not to be assignable
     */
    public abstract boolean mayBeAssignable();

    /**
     *
     */
    public NounExpr asNoun() {
        return this;
    }

    /**
     *
     */
    public boolean isOuter() {
        return false;
    }

    /**
     *
     */
    public Object welcome(ETreeVisitor visitor) {
        return visitor.visitNounExpr(this, myName);
    }

    /**
     *
     */
    protected StaticScope computeStaticScope() {
        FlexMap namesRead = FlexMap.fromTypes(String.class, Void.class);
        namesRead.put(myName, null);
        return StaticScope.scopeRead(namesRead.snapshot());
    }

    /**
     * Default implementation of noun eval in terms of its slot.
     */
    protected Object subEval(EvalContext ctx, boolean forValue) {
        return getSlot(ctx).getValue();
    }

    /**
     * Get the value in the EvalContext.
     * TODO should this be public?
     */
    public Object getIn(EvalContext ctx) {
        return subEval(ctx, true);
    }

    /**
     *
     */
    public boolean matchBind(ConstList args,
                             Object specimen,
                             FlexList bindings) {
        NounExpr other;
        try {
            other = (NounExpr)Ref.resolution(specimen);
        } catch (ClassCastException cce) {
            //using a try/catch since success is typical and we have
            //to pay for the test in the cast anyway
            return false;
        }
        return myName.equals(other.myName);
    }

    /**
     *
     */
    public String name() {
        return myName;
    }

    /**
     *
     */
    public void subPrintOn(TextWriter out, int priority) throws IOException {
        out.print(myName);
    }

    /**
     * Return the kind of object that should be stored in a frame, assuming
     * an accessor of the same type as the receiver.
     * Default implementation of getRespresentation in terms of the slot.
     * Used for transferring the contents of the slot into a frame field
     * from an outer scope.
     */
    public Object getRepresentation(EvalContext ctx) {
        return getSlot(ctx);
    }

    /**
     * Return a slot object from the EvalContext for the noun designated by
     * the receiver.
     */
    public Slot getSlot(EvalContext ctx) {
        T.fail("This node should have been transformed");
        return null; //make compiler happy
    }

    /**
     * Return a noun that could access the representation of the receiver if
     * it were at in a frame at the given index.  This is used to maintain
     * final/var distinctions as slots are copied into frames.
     */
    public NounExpr asFieldAt(int index) {
        T.fail("This node should have been transformed");
        return null; //make compiler happy
    }

    /**
     * Default implementation of assign in terms of the slot.  Note that this
     * raises the correct exception if the slot is a final slot.
     */
    public void assign(EvalContext ctx, Object value) {
        getSlot(ctx).setValue(value);
    }

    /**
     * Initialize a final variable's value when it first comes into scope.
     */
    public void initFinal(EvalContext ctx, Object value) {
        initSlot(ctx, FinalSlotMaker.THE_ONE.makeSlot(value, null));
    }

    /**
     * Initialize a slot variable when it first comes into scope.
     */
    public void initSlot(EvalContext ctx, Slot slot) {
        T.fail("This node should have been transformed");
    }

    /**
     * Like subEval, but compiles instead of evaluates.
     */
    public void compile(int operation, SmallcapsEmitter emitter) // XXX make abstract
    {
        T.fail("XXX compile/2 unimplemented: " + getClass());
    }

}

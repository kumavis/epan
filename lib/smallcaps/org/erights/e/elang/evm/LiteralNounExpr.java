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
import org.erights.e.elang.scope.OuterScope;
import org.erights.e.elang.smallcaps.SmallcapsEmitter;
import org.erights.e.elib.base.SourceSpan;
import org.erights.e.elib.slot.FinalSlotMaker;
import org.erights.e.elib.slot.Slot;
import org.erights.e.elib.util.AlreadyDefinedException;

/**
 * A noun-expr for compile-time literals, particularly universal constants.
 *
 * @author <a href="mailto:tribble@e-dean.com">E. Dean Tribble</a>
 */
public class LiteralNounExpr extends TopNounExpr {

    private final Object myValue;
    private final int myIndex;

    public LiteralNounExpr(SourceSpan optSpan, String name, Object value, int index) {
        super(optSpan, name);
        myValue = value;
        myIndex = index;
    }

    /**
     *
     */
    public boolean mayBeAssignable() {
        return false;
    }

    /**
     *
     */
    public boolean isOuter() {
        return true;
    }

    /**
     *
     */
    public Slot getSlot(EvalContext ctx) {
        return FinalSlotMaker.THE_ONE.makeSlot(myValue, null);
    }

    /**
     *
     */
    public Slot getTopSlot(OuterScope outers) {
        return FinalSlotMaker.THE_ONE.makeSlot(myValue, null);
    }

    /**
     *
     */
    protected Object subEval(EvalContext ctx, boolean forValue) {
        return myValue;
    }

    public void compile(int operation, SmallcapsEmitter emitter)
    {
        T.require(operation == SmallcapsEmitter.OP_NOUN ||
                    operation == SmallcapsEmitter.OP_SLOT,
                  "Can't assign to a literal");
        emitter.emitVariable(operation, SmallcapsEmitter.ADDR_LITERAL, myIndex);
    }

    /**
     *
     */
    public NounExpr asFieldAt(int index) {
        return new FrameFinalNounExpr(getOptSpan(), name(), index);
    }

    /**
     *
     */
    public void initFinal(EvalContext ctx, Object value) {
        throw new AlreadyDefinedException
          ("Cannot redefine a universal constant" + name());
    }
}

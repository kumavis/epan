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
import org.erights.e.elib.slot.Slot;
import org.erights.e.elib.util.AlreadyDefinedException;

/**
 *
 *
 * @author <a href="mailto:tribble@e-dean.com">E. Dean Tribble</a>
 */
public class LiteralSlotNounExpr extends TopNounExpr {

    /**
     *
     */
    private final Slot mySlot;

    /**
     * 
     */
    private final int myIndex;

    /**
     *
     */
    public LiteralSlotNounExpr(SourceSpan optSpan, String name, Slot slot, int index) {
        super(optSpan, name);
        mySlot = slot;
        myIndex = index;
     }

    /**
     *
     */
    public boolean mayBeAssignable() {
        return true;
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
        return mySlot;
    }

    /**
     *
     */
    public Slot getTopSlot(OuterScope outers) {
        return mySlot;
    }

    /**
     *
     */
    protected Object subEval(EvalContext ctx, boolean forValue) {
        return mySlot.getValue();
    }

    public void compile(int operation, SmallcapsEmitter emitter)
    {
        T.require(operation == SmallcapsEmitter.OP_NOUN ||
                    operation == SmallcapsEmitter.OP_SLOT,
                  "Can't assign to a literal");
        emitter.emitVariable(operation, SmallcapsEmitter.ADDR_LITERAL_SLOT, myIndex);
    }

    /**
     *
     */
    public NounExpr asFieldAt(int index) {
        return this;
    }

    /**
     *
     */
    public void initFinal(EvalContext ctx, Object value) {
        throw new AlreadyDefinedException
          ("Cannot redefine a universal constant" + name());
    }
}

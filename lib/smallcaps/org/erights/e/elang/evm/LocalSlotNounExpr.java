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

import org.erights.e.elang.scope.EvalContext;
import org.erights.e.elang.smallcaps.SmallcapsEmitter;
import org.erights.e.elib.base.SourceSpan;
import org.erights.e.elib.oldeio.TextWriter;
import org.erights.e.elib.slot.Slot;

import java.io.IOException;

/**
 *
 *
 * @author <a href="mailto:tribble@e-dean.com">E. Dean Tribble</a>
 */
public class LocalSlotNounExpr extends NounExpr {

    private final int myIndex;

    public LocalSlotNounExpr(SourceSpan optSpan, String name, int index) {
        super(optSpan, name);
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
    public Slot getSlot(EvalContext ctx) {
        return (Slot)ctx.local(myIndex);
    }

    /**
     *
     */
    public NounExpr asFieldAt(int index) {
        return new FrameSlotNounExpr(getOptSpan(), name(), index);
    }

    /**
     *
     */
    public void initSlot(EvalContext ctx, Slot slot) {
//System.out.println("Initing: " + name() + " at" + myIndex);
        ctx.initLocal(myIndex, slot);
    }

    public int compileRepresentation() {
        return SmallcapsEmitter.OP_SLOT;
    }

    public void compile(int operation, SmallcapsEmitter emitter) {
        emitter.emitVariable(operation, SmallcapsEmitter.ADDR_LOCAL_SLOT, myIndex);
    }
    
    /**
     *
     */
    public void subPrintOn(TextWriter out, int priority) throws IOException {
        super.subPrintOn(out, priority);
//        out.print("$lv", new Integer(myIndex));
    }
}

/*
 *
 */
package org.erights.e.elang.smallcaps;

import org.erights.e.develop.exception.ThrowableSugar;
import org.erights.e.elib.base.Ejection;

/**
 *
 * @author <a href="mailto:darius@accesscom.com>Darius Bacon</a>
 */
public class CatchHandler extends SmallcapsHandler {

    private final SmallcapsActivation myActivation;
    
    private final int myPC;
    
    private final int myOperandHeight;
 
    /**
     * @param activation
     * @param label
     * @param myTOS
     */
    public CatchHandler(SmallcapsActivation activation, int pc, int operandHeight) {
        myActivation = activation;
        myPC = pc;
        myOperandHeight = operandHeight;
    }

    /**
     * @see org.erights.e.elang.smallcaps.SmallcapsHandler#handle(java.lang.Throwable)
     */
    public boolean handle(Throwable problem) {
        Throwable leaf = ThrowableSugar.leaf(problem);
        if (leaf instanceof Ejection) {
            return false;
        }
        myActivation.eject(myPC, myOperandHeight);
        myActivation.push(problem);
        return true;
    }

    /**
     * @see org.erights.e.elang.smallcaps.SmallcapsHandler#unwind()
     */
    public void unwind() { }
}

/*
 *
 */
package org.erights.e.elang.smallcaps;

import org.erights.e.elib.base.Ejector;

/**
 *
 */
class EscapeHandler extends SmallcapsHandler {

    private final SmallcapsActivation myActivation;
    
    private final int myPC;
    
    private final int myOperandHeight;
    
    private final Ejector myEjector;
    
    private final boolean myOnly;
    
    /**
     */
    public EscapeHandler(SmallcapsActivation activation, 
                          int pc, 
                          int operandHeight,
                          Ejector ejector,
                          boolean only) {
        myActivation = activation;
        myPC = pc;
        myOperandHeight = operandHeight;
        myEjector = ejector;
        myOnly = only;
    }

    /**
     * 
     * @param th
     * @return true iff this problem was ours to handle
     */
    public boolean handle(Throwable th) {
        try {
            if (!myEjector.isMine(th)) {
                return false;
            }
            myActivation.eject(myPC, myOperandHeight);
            if (!myOnly) {
                myActivation.push(myEjector.result(th));
            }
            return true;
        } finally {
            myEjector.disable();            
        }
    }

    /**
     * @see org.erights.e.elang.smallcaps.SmallcapsHandler#unwind()
     */
    public void unwind() {
        myEjector.disable();
    }
}

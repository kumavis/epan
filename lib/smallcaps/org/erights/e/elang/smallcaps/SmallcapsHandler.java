package org.erights.e.elang.smallcaps;

/**
 * Represents an exception handler/unwinder in the Smallcaps virtual
 * machine.
 *
 * @author Mark S. Miller
 * @author <a href="mailto:darius@accesscom.com">Darius Bacon</a>
 */
public abstract class SmallcapsHandler {
    
    
    public abstract boolean handle(Throwable th);
    
    /**
     * Disable any ejector, and run any `finally' code.
     */
    public abstract void unwind();
}

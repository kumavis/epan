package org.erights.e.elang.interp;

import org.erights.e.elib.tables.FlexList;

/**
 * Holds the literal values in the universal scope that are common to all
 * E virtual machines.  XXX refactor all this to avoid mutable global state
 * 
 * @author <a href="mailto:darius@accesscom.com>Darius Bacon</a>
 */
public class GlobalLiterals {

    public static final GlobalLiterals THE_ONE = new GlobalLiterals();
    
    private final FlexList myLiterals = FlexList.make(50);
 
    /**
     * Prevent instantiation.
     */
    private GlobalLiterals() { }

    /**
     * Add a literal and return its index.
     */
    /*package*/ synchronized int push(Object value) {
        int i = myLiterals.size();
        myLiterals.push(value);
        return i;
    }

    public Object get(int index) {
        return myLiterals.get(index);
    }
}

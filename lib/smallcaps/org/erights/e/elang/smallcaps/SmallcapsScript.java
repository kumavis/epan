/*
 *
 */
package org.erights.e.elang.smallcaps;

import org.erights.e.elib.tables.ConstList;

/**
 *
 * @author <a href="mailto:darius@accesscom.com>Darius Bacon</a>
 */
public class SmallcapsScript {

    private final String[] myStrings;
    
    private final ConstList myScripts;
    
    private final ConstList myMethods;

    private final int myOptMatcherLabel;
        
    private final byte[] myCode;
    
    public SmallcapsScript(String[] strings, 
                           ConstList scripts, 
                           ConstList methods,
                           int optMatcherLabel,
                           byte[] code) {
        myStrings = strings;
        myScripts = scripts;
        myMethods = methods;
        myOptMatcherLabel = optMatcherLabel;
        myCode = code;    //XXX clone
    }
    
    public String getString(int index) { 
        return myStrings[index];
    }
    
    public SmallcapsScript getScript(int index) {
        return (SmallcapsScript)myScripts.get(index);
    }

    public byte[] getCode() { 
        return myCode; 
    }

    /**
     * @param verb
     * @param arity
     * @return
     */
    public int findMethod(String verb, int arity) {
        for (int i = 0; i < myMethods.size(); i++) {
            SmallcapsMethod m = (SmallcapsMethod)myMethods.get(i);
            if (m.myArity == arity && m.myVerb.equals(verb)) {
                return m.myLabel;   //XXX resolve
            }
        }
        return -1;
    }

    /**
     * @return
     */
    public int findMatcher() {
        return myOptMatcherLabel;
    }
}

package org.erights.e.elang.smallcaps;

//Copyright 2003 Combex, Inc. under the terms of the MIT X license
//found at http://www.opensource.org/licenses/mit-license.html ...............

/**
 *
 * @author <a href="mailto:darius@accesscom.com>Darius Bacon</a>
 */
public class SmallcapsMethod {

    final String myVerb;
    
    final int myArity;
    
    final int myLabel;
    
    public SmallcapsMethod(String verb, int arity, int entryLabel) {
        myVerb = verb;
        myArity = arity;
        myLabel = entryLabel;
    }
}

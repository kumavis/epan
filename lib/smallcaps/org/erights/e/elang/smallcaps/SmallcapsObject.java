/*
 */
package org.erights.e.elang.smallcaps;

import org.erights.e.develop.assertion.T;
import org.erights.e.elang.scope.EvalContext;
import org.erights.e.elang.scope.OuterScope;
import org.erights.e.elib.base.Callable;
import org.erights.e.elib.base.Script;
import org.erights.e.elib.base.TypeDesc;
import org.erights.e.elib.sealing.Brand;
import org.erights.e.elib.sealing.SealedBox;
import org.erights.e.elib.tables.ConstList;

/**
 * 
 */
public class SmallcapsObject implements Callable {

    private final Object[] myFields;
    
    private final OuterScope myOuters;

    private final SmallcapsScript myScript;
    
    /**
     * 
     */
    public SmallcapsObject(Object[] fields, 
                           OuterScope outers,
                           SmallcapsScript script) {
        myFields = fields;
        myOuters = outers;
        myScript = script;
    }
    
    /**
     * @see org.erights.e.elib.base.Callable#optShorten(java.lang.String, java.lang.Object[])
     */
    public Script optShorten(String verb, Object[] args) {
        //XXX have this return a SmallcapsActivation? or SmallcapsScript, anyway
        return null;
    }

    private int resolve(int label) {
        //XXX ugh
        return myScript.getCode().length - label;
    }
    
    /**
     * @see org.erights.e.elib.base.Callable#callAll(java.lang.String, java.lang.Object[])
     */
    public Object callAll(String verb, Object[] args) {
        int entryLabel = myScript.findMethod(verb, args.length);
        if (0 <= entryLabel) {
            int maxLocals = 42;  //XXX
            EvalContext ctx = EvalContext.make(maxLocals, myFields, myOuters);
            SmallcapsActivation activation = 
              new SmallcapsActivation(myScript, resolve(entryLabel), ctx);
            activation.pushN(args);
            return activation.eval();
        } else {
            entryLabel = myScript.findMatcher();
            if (0 <= entryLabel) {
                int maxLocals = 42;  //XXX
                EvalContext ctx = EvalContext.make(maxLocals, myFields, myOuters);
                SmallcapsActivation activation = 
                  new SmallcapsActivation(myScript, resolve(entryLabel), ctx);
                ConstList message = 
                  ConstList.fromArray(new Object[] { verb, ConstList.fromArray(args) });
                activation.push(message);
                return activation.eval();
            } else {
                T.fail("XXX no such method, or Miranda method");
                return null;
            }
        }
    }

    /**
     * @see org.erights.e.elib.base.Callable#getAllegedType()
     */
    public TypeDesc getAllegedType() {
        T.fail("XXX unimplemented");
        return null;
    }

    /**
     * @see org.erights.e.elib.base.Callable#respondsTo(java.lang.String, int)
     */
    public boolean respondsTo(String verb, int arity) {
        T.fail("XXX unimplemented");
        return false;
    }

    /**
     * @see org.erights.e.elib.sealing.Amplifiable#getOptSealedDispatch(org.erights.e.elib.sealing.Brand)
     */
    public SealedBox getOptSealedDispatch(Brand brand) {
        T.fail("XXX unimplemented");
        return null;
    }
}

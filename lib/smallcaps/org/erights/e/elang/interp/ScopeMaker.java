package org.erights.e.elang.interp;

// Copyright 2002 Combex, Inc. under the terms of the MIT X license
// found at http://www.opensource.org/licenses/mit-license.html ...............

import org.erights.e.elang.evm.LiteralNounExpr;
import org.erights.e.elang.evm.LiteralSlotNounExpr;
import org.erights.e.elang.evm.NounExpr;
import org.erights.e.elang.evm.OuterNounExpr;
import org.erights.e.elang.scope.OuterScope;
import org.erights.e.elang.scope.ScopeMap;
import org.erights.e.elib.slot.FinalSlotMaker;
import org.erights.e.elib.slot.RuinedSlot;
import org.erights.e.elib.slot.Slot;
import org.erights.e.elib.tables.ESet;
import org.erights.e.elib.tables.FlexList;
import org.erights.e.elib.tables.FlexMap;
import org.erights.e.elib.tables.Twine;

/**
 *
 * @author <a href="mailto:tribble@e-dean.com">E. Dean Tribble</a>
 */
class ScopeMaker {

    static private final int DEFAULT_SIZE = 50;

    private final FlexList myOuters;

    private final FlexMap myBindings;

    /**
     *
     */
    public ScopeMaker() {
        this(FlexList.fromType(Slot.class, DEFAULT_SIZE),
             FlexMap.fromTypes(String.class, NounExpr.class, DEFAULT_SIZE));
    }

    /**
     *
     */
    private ScopeMaker(FlexList outers, FlexMap bindings) {
        myOuters = outers;
        myBindings = bindings;
    }

    /**
     *
     */
    public ScopeMaker copy() {
        return new ScopeMaker(myOuters.diverge(),
                             myBindings.diverge());
    }

    /**
     *
     */
    public ESet keys() {
        return myBindings.domain();
    }

    /**
     *
     */
    public OuterScope scope(String optFQNPrefix) {
        return scope(optFQNPrefix, false);
    }

    /**
     *
     */
    public OuterScope scope(String optFQNPrefix, boolean isMutable) {
        ScopeMap outerNouns = ScopeMap.make(myBindings.snapshot());
        int outerCount = myOuters.size();
        //int outerSpace = outerCount + ScopeSetup.OUTER_SPACE;
        Slot[] outers = (Slot[])myOuters.getArray(Slot.class);
        return OuterScope.make(outerNouns,
                               outers,
                               outerCount,
                               isMutable,
                               optFQNPrefix);
    }

    /**
     * Make a binding for a noun that will be compiled as a literal.
     */
    public void comp(String name, Object value) {
        int i = GlobalLiterals.THE_ONE.push(value);
        myBindings.put(name, new LiteralNounExpr(null, name, value, i));
    }

    /**
     * Make a binding for a literal noun whose value is srcstr lazily evaluated 
     * inside scope.
     */
    public void comp(String name, Object scope, String srcstr) {
        Twine source = Twine.fromString(srcstr);
        Slot slot = new LazyEvalSlot(scope, source);
        int i = GlobalLiterals.THE_ONE.push(slot);
        //XXX pass i in
        myBindings.put(name, new LiteralSlotNounExpr(null, name, slot));
    }

    /**
     *
     */
    public void init(String name, Object value) {
        Slot slot = FinalSlotMaker.THE_ONE.makeSlot(value, null);
        initSlot(name, slot);
    }

    /**
     *
     */
    public void init(String name, Object scope, String srcstr) {
        Twine source = Twine.fromString(srcstr);
        Slot slot = new LazyEvalSlot(scope, source);
        initSlot(name, slot);
    }

    /**
     *
     */
    public void ruin(String name, String complaint) {
        initSlot(name, new RuinedSlot(new RuntimeException(complaint)));
    }

    /**
     *
     */
    private void initSlot(String name, Slot slot) {
        int i = myOuters.size();
        myOuters.push(slot);
        myBindings.put(name, new OuterNounExpr(null, name, i), true);
    }
}

package org.erights.e.elang.smallcaps;

import org.erights.e.elang.evm.EExpr;

import org.erights.e.elang.scope.Scope;
import org.erights.e.elang.scope.ScopeMap;
import org.erights.e.elang.visitors.BindFramesVisitor;
import org.erights.e.elang.visitors.DefBehaviorVisitor;

/**
 * Test scaffolding.
 */
public class SmallcapsTester {

    private SmallcapsTester() { }
    
    public static final SmallcapsTester THE_ONE = new SmallcapsTester();
	    
    /**
     */
    public SmallcapsExpr compile(EExpr eExpr, Scope scope) {
        // Just in case it's not already fixed.
        DefBehaviorVisitor dbv =
          new DefBehaviorVisitor(scope.getOptFQNPrefix());
        EExpr fixedExpr = dbv.xformEExpr(eExpr);

        // Bind names and do a few simple optimizations.
        ScopeMap map = scope.getScopeMap();
        BindFramesVisitor bfv = BindFramesVisitor.make(scope);
        EExpr realExpr = bfv.xformEExpr(fixedExpr);

        return new SmallcapsExpr(realExpr, encodeEExpr(realExpr), bfv.maxLocals());
    }

    /**
     */
    private SmallcapsScript encodeEExpr(EExpr eExpr) {
        SmallcapsEncoder encoder = new SmallcapsEncoder();
        SmallcapsVisitorTable visitors = new SmallcapsVisitorTable(encoder);
        encoder.emitReturn();
        visitors.forValue.run(eExpr);
        encoder.emitContourTop();
        return encoder.getScript();
    }
}

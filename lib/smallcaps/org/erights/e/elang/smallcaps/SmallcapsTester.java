package org.erights.e.elang.smallcaps;

import java.math.BigInteger;

import org.erights.e.elang.evm.CallExpr;
import org.erights.e.elang.evm.DefineExpr;
import org.erights.e.elang.evm.EExpr;
import org.erights.e.elang.evm.FinalPattern;
import org.erights.e.elang.evm.IfExpr;
import org.erights.e.elang.evm.LiteralExpr;
import org.erights.e.elang.evm.NounExpr;
import org.erights.e.elang.evm.SeqExpr;
import org.erights.e.elang.evm.SimpleNounExpr;
import org.erights.e.elang.evm.SlotExpr;

import org.erights.e.elang.scope.Scope;
import org.erights.e.elang.scope.ScopeMap;
import org.erights.e.elang.visitors.BindFramesVisitor;
import org.erights.e.elang.visitors.DefBehaviorVisitor;

public class SmallcapsTester {

    LiteralExpr o0 = new LiteralExpr(null, BigInteger.valueOf(0));
    LiteralExpr o1 = new LiteralExpr(null, BigInteger.valueOf(1));
    LiteralExpr o2 = new LiteralExpr(null, BigInteger.valueOf(2));
    LiteralExpr o3 = new LiteralExpr(null, BigInteger.valueOf(3));
    LiteralExpr o55 = new LiteralExpr(null, BigInteger.valueOf(55));

    NounExpr any = new SimpleNounExpr(null, "any");
    NounExpr TRUE = new SimpleNounExpr(null, "true");
    NounExpr FALSE = new SimpleNounExpr(null, "false");
    NounExpr y = new SimpleNounExpr(null, "y");

    EExpr triv1 = o55;

    EExpr triv2 = any;

    EExpr triv3 = new CallExpr(null, new SlotExpr(null, any), "getValue",
			       new EExpr[] { });

    EExpr triv13 = new CallExpr(null, o2, "add", new EExpr[] { o3 });

    EExpr triv18 = new IfExpr(null, TRUE, o0, o1);
    EExpr triv19 = new IfExpr(null, FALSE, o0, o1);

    EExpr triv17 = new SeqExpr(null, new EExpr[] {
	new DefineExpr(null, new FinalPattern(null, "y", y, any), o2),
	y
    });

    private SmallcapsTester() { }
    
    public static final SmallcapsTester THE_ONE = new SmallcapsTester();
	    
    /**
     */
    public Object compile(EExpr eExpr, Scope scope) {

        // Just in case it's not already fixed.
        DefBehaviorVisitor dbv =
          new DefBehaviorVisitor(scope.getOptFQNPrefix());
        EExpr fixedExpr = dbv.xformEExpr(eExpr);

//        // Collect PatternMap information for auditing.
//        BindPatternsVisitor bpv = BindPatternsVisitor.make(scope);
//        bpv.run(fixedExpr);

        // Bind names and do a few simple optimizations.
        ScopeMap map = scope.getScopeMap();
        BindFramesVisitor bfv = BindFramesVisitor.make(scope);
        EExpr realExpr = bfv.xformEExpr(fixedExpr);

        // XXX compile here
        // EvalContext ctx = scope.newContext(bfv.maxLocals());
        // Object result = realExpr.subEval(ctx, true);

        return compileBound(realExpr);
    }

    /**
     * @param eExpr a Bound-E expression 
     */
    public SmallcapsExpr compileBound(EExpr eExpr) {
	byte[] bytecode = 
	    SmallcapsVisitorTable.encodeEExpr(eExpr,
					      new SmallcapsEncoder());
	return new SmallcapsExpr(eExpr, bytecode);
    }
}

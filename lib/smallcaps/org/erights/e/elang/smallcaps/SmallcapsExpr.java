package org.erights.e.elang.smallcaps;

// Copyright 2002 Combex, Inc. under the terms of the MIT X license
// found at http://www.opensource.org/licenses/mit-license.html ...............

import org.erights.e.elang.evm.EExpr;
import org.erights.e.elang.evm.StaticScope;
import org.erights.e.elang.scope.EvalContext;
import org.erights.e.elang.scope.Scope;
import org.erights.e.elang.visitors.ETreeVisitor;
import org.erights.e.elib.oldeio.TextWriter;
import org.erights.e.elib.tables.ConstList;
import org.erights.e.elib.tables.FlexList;

import java.io.IOException;

/**
 *
 * @author Mark S. Miller
 * @author <a href="mailto:darius@accesscom.com">Darius Bacon</a>
 */
public class SmallcapsExpr extends EExpr {

    /**
     * A Bound-E AST
     */
    private final EExpr myExprTree;

    /**
     *
     */
    private final byte[] myCode;

    /**
     *
     */
    public SmallcapsExpr(EExpr exprTree, byte[] code) {
        super(exprTree.getOptSpan());
        myExprTree = exprTree;
        myCode = code;
    }

    /**
     *
     */
    protected StaticScope computeStaticScope() {
        return myExprTree.staticScope();
    }

    /**
     *
     */
    public Object welcome(ETreeVisitor visitor) {
        return myExprTree.welcome(visitor);
    }

    /**
     *
     */
    public boolean matchBind(ConstList args,
                             Object specimen,
                             FlexList bindings) {
        return myExprTree.matchBind(args, specimen, bindings);
    }

    /**
     * We need to override top-level eval/1 because the default method
     * transforms us back into a Bound-E expression and then evaluates that.
     */
    public Object eval(Scope scope) {
        return EExpr.eval(this, scope, 100);  //XXX need maxLocals!
    }
    
    /**
     *
     */
    protected Object subEval(EvalContext ctx, boolean forValue) {
        SmallcapsActivation activation =
          new SmallcapsActivation(myCode, 0, ctx);
        return activation.eval();
    }

    /**
     *
     */
    public void subPrintOn(TextWriter out, int priority)
      throws IOException {
        myExprTree.subPrintOn(out, priority);
    }
}

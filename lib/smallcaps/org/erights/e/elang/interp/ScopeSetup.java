package org.erights.e.elang.interp;

/*
The contents of this file are subject to the Electric Communities E Open
Source Code License Version 1.0 (the "License"); you may not use this file
except in compliance with the License. You may obtain a copy of the License
at http://www.communities.com/EL/.

Software distributed under the License is distributed on an "AS IS" basis,
WITHOUT WARRANTY OF ANY KIND, either express or implied. See the License for
the specific language governing rights and limitations under the License.

The Original Code is the Distributed E Language Implementation, released
July 20, 1998.

The Initial Developer of the Original Code is Electric Communities.
Copyright (C) 1998 Electric Communities. All Rights Reserved.

Contributor(s): ______________________________________.
*/

import org.capml.quasi.XMLQuasiParser;
import org.erights.e.elang.evm.EExpr;
import org.erights.e.elang.scope.OuterScope;
import org.erights.e.elang.scope.Scope;
import org.erights.e.elang.smallcaps.SmallcapsTester;
import org.erights.e.elang.syntax.EParser;
import org.erights.e.elib.base.ClassDesc;
import org.erights.e.elib.base.MessageDesc;
import org.erights.e.elib.base.ParamDesc;
import org.erights.e.elib.base.SourceSpan;
import org.erights.e.elib.eio.EIO;
import org.erights.e.elib.oldeio.TextWriter;
import org.erights.e.elib.prim.E;
import org.erights.e.elib.prim.StaticMaker;
import org.erights.e.elib.prim.Thrower;
import org.erights.e.elib.ref.Ref;
import org.erights.e.elib.ref.Resolver;
import org.erights.e.elib.serial.DeepFrozenAuditor;
import org.erights.e.elib.serial.DeepPassByCopyAuditor;
import org.erights.e.elib.serial.PassByConstructionAuditor;
import org.erights.e.elib.serial.PassByCopyAuditor;
import org.erights.e.elib.serial.PersistentAuditor;
import org.erights.e.elib.slot.*;
import org.erights.e.elib.tables.*;
import org.erights.e.elib.util.ClassCache;
import org.erights.e.elib.vat.Vat;
import org.erights.e.meta.java.io.FileGetter;
import org.quasiliteral.quasiterm.QBuilder;
import org.quasiliteral.text.SimpleQuasiParser;

/**
 * The initial namespaces seen by the E language programmer.
 *
 * @author Mark S. Miller
 * @author <a href="mailto:tribble@e-dean.com">E. Dean Tribble</a>
 */
public abstract class ScopeSetup {

    // number of spaces to leave for more outers.
    static final int OUTER_SPACE = 1000;

    /**
     * Return the set of variable names defined in the safe scope that
     * may not be shadowed (ie, redefined).
     */
    static public final ConstSet NonShadowable =
      safeMaker("__NonShadowable.").keys().snapshot();

    /**
     * return null if not found
     */
    static private Class getClass(String fqName) {
        try {
            return ClassCache.forName(fqName);
        } catch (ClassNotFoundException cnfe) {
            return null;
        }
    }

    /**
     *
     *
     */
    static private ScopeMaker universalMaker(Ref safeScopeVow) {

        ScopeMaker um = new ScopeMaker();

        // The E expansion generates references to these:
        um.comp("null", null);
        um.comp("false", Boolean.FALSE);
        um.comp("true", Boolean.TRUE);
        um.comp("throw", Thrower.THE_ONE);
        um.comp("__loop", Loop.THE_ONE);
        um.comp("require", safeScopeVow,
                "<import:org.erights.e.elang.interp.require>");

        um.comp("__makeList", ConstList.GetMaker());
        um.comp("__makeMap", ConstMap.GetMaker());
        um.comp("__makeTwine", Twine.GetTwineMaker());
        um.comp("__makeSourceSpan", SourceSpan.SourceSpanMaker);
        um.comp("__makeOrderedSpace", safeScopeVow,
                "<import:org.erights.e.elang.coord.OrderedSpaceMaker>");

        um.comp("__makeProtocolDesc", ProtocolDesc.ProtocolDescMaker);
        um.comp("__makeMessageDesc", MessageDesc.GetMessageDescMaker());
        um.comp("__makeParamDesc", ParamDesc.GetParamDescMaker());

        um.comp("__auditedBy", AuditChecker.THE_ONE);

        um.comp("settable", SettableSlotMaker.THE_ONE);
        um.comp("final", FinalSlotMaker.THE_ONE);
        um.comp("__defineSlot", SlotDefiner.THE_ONE);
        um.comp("any", SimpleSlotMaker.THE_ONE);
        um.comp("void", VoidMaker.THE_ONE);

        /*
         * Like the above, these are not shadowable and in the universal
         * scope, but, except where marked, are not implicitly used by the
         * E expansion.
         */
        um.comp("nullOk", NullOkMaker.THE_ONE);
        um.comp("near", safeScopeVow,
                "<import:org.erights.e.elib.slot.near>");
        um.comp("vow", safeScopeVow,
                "<import:org.erights.e.elang.interp.vow>");
        um.comp("rcvr", safeScopeVow,
                "<import:org.erights.e.elang.interp.rcvr>");
        um.comp("sturdy", safeScopeVow,
                "<import:net.captp.jcomm.SturdyRef> asType()");
        um.comp("pbc", PassByConstructionAuditor.THE_ONE);
        um.comp("PassByCopy", PassByCopyAuditor.THE_ONE);
        um.comp("DeepFrozen", DeepFrozenAuditor.THE_ONE);
        um.comp("DeepPassByCopy", DeepPassByCopyAuditor.THE_ONE);
        um.comp("PersistentAuditor", PersistentAuditor.THE_ONE);

        um.comp("int", safeScopeVow,
                "__makeOrderedSpace(" +
                "<import:java.math.BigInteger> asType(), \"int\")");
        um.comp("float64", safeScopeVow,
                "__makeOrderedSpace(" +
                "<import:java.lang.Double> TYPE(), \"float64\")");
        um.comp("char", safeScopeVow,
                "__makeOrderedSpace(" +
                "<import:java.lang.Character> TYPE(), \"char\")");
        um.comp("boolean", ClassDesc.make(Boolean.class));

        um.comp("String", ClassDesc.make(String.class));
        um.comp("Twine", ClassDesc.make(Twine.class));
        um.comp("TextWriter", ClassDesc.make(TextWriter.class));

        um.comp("simple__quasiParser", SimpleQuasiParser.THE_ONE);
        um.comp("rx__quasiParser", safeScopeVow,
                "<import:org.erights.e.elang.interp.PerlMatchMakerMaker>");
        um.comp("e__quasiParser", EParser.EParserMaker);
        um.comp("epatt__quasiParser", safeScopeVow,
                "<import:org.erights.e.elang.syntax.epatt__quasiParser>");
        um.comp("sml__quasiParser", XMLQuasiParser.XMLQuasiParserMaker);
        um.comp("term__quasiParser", QBuilder.term__quasiParser);

//        um.ruin("traceln", "traceln not yet implemented");
        return um;
    }

    /**
     *
     */
    static private ScopeMaker safeMaker(String fqnPrefix) {

        Object[] promise = Ref.promise();
        Ref safeScopeVow = (Ref)promise[0];
        Resolver safeScopeResolver = (Resolver)promise[1];

        promise = Ref.promise();
        Ref importerVow = (Ref)promise[0];
        Resolver importerResolver = (Resolver)promise[1];

        ScopeMaker sm = universalMaker(safeScopeVow).copy();

        // The E expansion generates references to these:
        sm.init("E", safeScopeVow,
                "<import:org.erights.e.elang.interp.E>");   // not uconstant
        sm.init("Ref", Ref.GetRefMaker());                  // not uconstant??
        sm.init("EIO", EIO.EIOMaker);
        sm.init("__equalizer", Equalizer.make());
        sm.init("promiseAllFulfilled", safeScopeVow,        // not uconstant?
                "<import:org.erights.e.elang.interp.promiseAllFulfilled>");

        // The E expansion does not generate references to these:
        sm.init("help", new Help());                        // not uconstant?

        sm.init("resource__uriGetter",
                StaticMaker.make(ResourceUriGetter.class)); // not uconstant!!
        sm.init("type__uriGetter", new TypeLoader());       // not uconstant
        sm.init("safeScope", safeScopeVow);                 // not uconstant
        sm.init("import__uriGetter", importerVow);          // not uconstant!!

        Object[] smallcapsPromise = Ref.promise();
        Ref smallcapsVow = (Ref)smallcapsPromise[0];
        Resolver smallcapsResolver = (Resolver)smallcapsPromise[1];
        sm.init("smallcaps__uriGetter", smallcapsVow);

        OuterScope safeScope = sm.scope(fqnPrefix);
        safeScopeResolver.resolve(safeScope);
        importerResolver.resolve(new LoaderImpl(safeScope));

        smallcapsResolver.resolve(
          new LoaderImpl(safeScope, null, 
            new LoaderImpl.Evaluator() {
                public Object eval(EExpr eExpr, Scope scope) {
                    return SmallcapsTester.THE_ONE.compile(eExpr, scope).eval(scope);
                }
            }));

        return sm;
    }

    /**
     * Returns a fresh instantiation of the safe scope.  This scope
     * contains only transitively immutable objects, or objects like the
     * importer (bound to "import:") with transparent-enough caches.  It
     * conveys no substantial authority, and so can be given out freely.
     */
    static public OuterScope safeScope(String fqnPrefix) {
        ScopeMaker maker = safeMaker(fqnPrefix).copy();
        return maker.scope(fqnPrefix);
    }

    /**
     * Gets an import__uriGetter evaluated in its own safeScope.
     */
    static public Loader import__uriGetter(String fqnPrefix) {
        Scope safe = ScopeSetup.safeScope(fqnPrefix);
        return (Loader)Ref.resolution(safe.get("import__uriGetter"));
    }

    /**
     * Returns a fresh instantiation of the privileged scope.
     * <p>
     * This scope contains the root magic powers, so should only be given to
     * fully trusted entities.
     */
    static public OuterScope privileged(String fqnPrefix,
                                        boolean interactive,
                                        TextWriter altout,
                                        TextWriter alterr,
                                        CmdLoop interp) {
        return privileged(fqnPrefix,
                          interactive,
                          altout,
                          alterr,
                          interp.getProps(),
                          interp,
                          null);
    }

    /**
     * If the interp isn't resolved yet, the props and vat must be provided
     * explicitly.
     *
     * @param optVat If null, uses the current vat.
     */
    static public OuterScope privileged(String fqnPrefix,
                                        boolean interactive,
                                        TextWriter altout,
                                        TextWriter alterr,
                                        ConstMap props,
                                        Object interpVow,
                                        Vat optVat) {
        if (null == optVat) {
            optVat = Vat.getCurrentVat();
        }
        // XXX need some decent way to handle magic powers.
        StaticMaker entropyMaker =
          StaticMaker.make(getClass("net.vattp.security.ESecureRandom"));
        Object optEntropy = E.call(entropyMaker, "getESecureRandom");
        StaticMaker timerMaker =
          StaticMaker.make(getClass("org.erights.e.extern.timer.Timer"));
        Object optTimer = E.call(timerMaker, "theTimer");

        Object optIntroducer = null;
        Object optIncarnateSturdyRef = null;
        Object optMakeSturdyRef = null;

        Class optIntroducerClass = getClass("net.captp.jcomm.Introducer");
        if (null == optIntroducerClass) {
            //We're space-time-local.  Leave the above magic powers as null
        } else {
            //We're distributed.  Obtain the powers.
            StaticMaker introMaker = StaticMaker.make(optIntroducerClass);
            Object[] pair = (Object[])E.call(introMaker,
                                             "makePair",
                                             props,
                                             optEntropy,
                                             optTimer);
            optIntroducer = pair[0];
            optIncarnateSturdyRef = pair[1];
        }

        Object[] promise = Ref.promise();
        Ref privScopeVow = (Ref)promise[0];
        Resolver privResolver = (Resolver)promise[1];

        ScopeMaker pm = safeMaker(fqnPrefix).copy();

        pm.init("file__uriGetter", StaticMaker.make(FileGetter.class));
        pm.init("fileURL__uriGetter", new URLGetter("file"));
        pm.init("http__uriGetter", new URLGetter("http"));
        pm.init("ftp__uriGetter", new URLGetter("ftp"));
        pm.init("gopher__uriGetter", new URLGetter("gopher"));
        pm.init("news__uriGetter", new URLGetter("news"));
        pm.init("cap__uriGetter", optIntroducer);

        pm.init("makeCommand", privScopeVow,
                "<import:org.erights.e.elib.extern.CommandMakerAuthor>(" +
                "<unsafe:java.lang.Runtime> getRuntime())");

        pm.init("stdout", altout);
        pm.init("stderr", alterr);
        pm.init("print", privScopeVow,
                "{def print {\n" +
                "    match [==\"run\", args :any] {\n" +
                "        stdout printAll(args)\n" +
                "    }\n" +
                "}}");
        pm.init("println", privScopeVow,
                "{def println {\n" +
                "    match [==\"run\", args :any] {\n" +
                "        stdout printAll(args)\n" +
                "        stdout println()\n" +
                "    }\n" +
                "}}");
        pm.init("interp", interpVow);

        pm.init("entropy", optEntropy);
        pm.init("timer", optTimer);
        pm.init("introducer", optIntroducer);
        pm.init("incarnateSturdyRef", optIncarnateSturdyRef);

        if (null == optIntroducerClass) {
            //If we're space-local (non-distributed), then we're time-local as
            //well.
            pm.init("getPrivilegedSuture", null);
            pm.init("Persistent", null);
            pm.init("makeSturdyRef", null);
            pm.init("timeMachine", null);
        } else {
            //If we're distributed, then we might be persistent.
            pm.init("getPrivilegedSuture", privScopeVow,
                    "<import:org.erights.e.extern.persist." +
                    "getPrivilegedSutureAuthor>(privilegedScope)");
            pm.init("Persistent", privScopeVow,
                    "<import:org.erights.e.elib.serial.PersistentAuditor>(\n" +
                    "    getPrivilegedSuture)");
            pm.init("makeSturdyRef", privScopeVow,
                    "<unsafe:org.erights.e.extern.persist.SturdyRefMaker>(\n" +
                    "    introducer, timer, incarnateSturdyRef, Persistent)");
            pm.init("timeMachine", privScopeVow,
                    "{def initTimeMachine := \n" +
                    " <import:org.erights.e.extern.persist.initTimeMachine>\n"+
                    " initTimeMachine(privilegedScope)\n" +
                    "}");
        }

        //XXX swing: and awt: are still importable through unsafe:, even when
        //the runnerKind isn't "awt".  This needs to be fixed or something.
        //Likewise with swt:
        pm.init("unsafe__uriGetter", new UnsafeLoader());

        pm.init("currentVat", optVat);

        String runeName = "<import:org.erights.e.elang.cmd.runeAuthor>";
        pm.init("rune", privScopeVow,
                runeName + "([\"metaout\" => stdout,\n" +
                "\"metaerr\" => stderr,\n" +
                "\"defaultProps\" => interp.getProps()] |\n" +
                runeName + ".defaultAuths(unsafe__uriGetter))");

        //not valid until we're in an awt Runner
        pm.init("awt__uriGetter", privScopeVow,
                "currentVat.requireKind(\"awt\")\n" +
                "<unsafe:java.awt.*>");
        pm.init("swing__uriGetter", privScopeVow,
                "currentVat.requireKind(\"awt\")\n" +
                "<unsafe:javax.swing.*>");
        pm.init("JPanel__quasiParser", privScopeVow,
                "currentVat.requireKind(\"awt\")\n" +
                "<import:org.erights.ex.swing.JPanelQParserMaker> " +
                "(awt__uriGetter, swing__uriGetter)");


        //not valid until we're in an swt Runner
        pm.init("swt__uriGetter", privScopeVow,
                "currentVat.requireKind(\"swt\")\n" +
                "<unsafe:org.eclipse.swt.*>");
        //XXX should eventually accommodate multiple Displays, one per
        //SWTRunner.
        pm.init("currentDisplay", privScopeVow,
                "currentVat.requireKind(\"swt\")\n" +
                "<swt:widgets.Display>.getDefault()");
        pm.init("swtGrid__quasiParser", privScopeVow,
                "currentVat.requireKind(\"swt\")\n" +
                "<import:org.erights.e.ui.swt.swtGridQParserMaker>()");

        //XXX this is test scaffolding for the compiler
        pm.init("compiler", SmallcapsTester.THE_ONE);
        pm.init("compile", privScopeVow,
            "def _(eexpr) :any { compiler.compile(eexpr, privilegedScope) }");
        pm.init("run", privScopeVow,
            "def _(eexpr) :any { compile(eexpr).eval(privilegedScope) }");

        pm.init("privilegedScope", privScopeVow);
        OuterScope privScope = pm.scope(fqnPrefix, interactive);
        privResolver.resolve(privScope);
        return privScope;
    }
}

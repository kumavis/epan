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

import org.erights.e.develop.assertion.T;
import org.erights.e.develop.exception.ThrowableSugar;
import org.erights.e.elang.evm.EExpr;
import org.erights.e.elang.scope.OuterScope;
import org.erights.e.elang.scope.Scope;
import org.erights.e.elang.syntax.EParser;
import org.erights.e.elib.oldeio.TextWriter;
import org.erights.e.elib.prim.SafeJ;
import org.erights.e.elib.prim.StaticMaker;
import org.erights.e.elib.ref.Ref;
import org.erights.e.elib.ref.Resolver;
import org.erights.e.elib.slot.FinalSlot;
import org.erights.e.elib.slot.FinalSlotMaker;
import org.erights.e.elib.slot.Slot;
import org.erights.e.elib.tables.FlexMap;
import org.erights.e.elib.tables.Twine;
import org.erights.e.elib.util.ClassCache;
import org.erights.e.meta.java.net.URLSugar;

import java.io.IOException;
import java.net.URL;

/**
 * The Loader bound to import__uriGetter.
 * <p>
 * As explained in the superclass comment, this must be thread-safe.
 *
 * @author Mark S. Miller
 * @author <a href="mailto:tribble@e-dean.com">E. Dean Tribble</a>
 */
class LoaderImpl implements Loader {

    interface Evaluator {
        Object eval(EExpr eExpr, Scope scope);
    }

    private final Evaluator myEvaluator;

    /**
     * The only thing we do with this is diverge from it, so diverge must be
     * thread-safe, and it must be thread-safe to mutate each diverged
     * scope in a separate thread.
     */
    private final OuterScope mySafeScope;

    /**
     * We assume that ClassLoaders are thread-safe
     */
    private final ClassLoader myOptLoader;

    /**
     * The values in the slots are either EStaticWrappers on Class objects
     * (for safe classes), PackageScopes (for packages), or whatever value a
     * .emaker file evaluated to, when interpreted in the safeScope.
     * <p>
     * Must synchronize access to this
     */
    private final FlexMap myAlreadyImported;

    /**
     *
     */
    LoaderImpl(OuterScope safeScope, 
               ClassLoader optLoader,
               Evaluator optEvaluator) {
        if (null == optEvaluator) {
            myEvaluator = new Evaluator() {
                public Object eval(EExpr eExpr, Scope scope) {
                    return eExpr.eval(scope);
                }
            };
        } else {
            myEvaluator = optEvaluator;
        }
        mySafeScope = safeScope;
        myOptLoader = optLoader;
        myAlreadyImported = FlexMap.fromTypes(String.class, FinalSlot.class);
    }

    /**
     * optLoader defaults to null.
     */
    LoaderImpl(OuterScope safeScope) {
        this(safeScope, null, null);
    }

    /** returns null if not found */
    private URL optResource(String rName) {
        if (myOptLoader == null) {
            return ClassLoader.getSystemResource(rName);
        } else {
            return myOptLoader.getResource(rName);
        }
    }

    /** returns null if not found */
    private Twine optESource(String fqName) {
        String rName = fqName.replace('.', '/') + ".emaker";
        URL resource = optResource(rName);
        if (resource == null) {
            return null;
        } else {
            try {
                return URLSugar.getTwine(resource);
            } catch (IOException ioe) {
                throw ThrowableSugar.backtrace(ioe, "getting E source");
            }
        }
    }

    /** null if not found.  Thrown exception if found but unsafe. */
    private StaticMaker getOptStaticMaker(String fqName) {
        Class clazz;
        try {
            //XXX should use myOptLoader, if not null
            clazz = ClassCache.forName(fqName);
        } catch (ClassNotFoundException cnfe) {
            return null;
        }
        if (! SafeJ.approve(clazz, true)) {
            //if fqName is not in the approved list
            throw new SecurityException(fqName + " not approved as safe");
        }
        return StaticMaker.make(clazz);
    }

    /**
     * Gets the value at fqName, and indicate whether it is itself DeepFrozen.
     * <p>
     * If not found, throws an exception.  Sets isConfinedPtr[0] according to
     * whether the result is itself DeepFrozen (transitively immutable &
     * non-authority granting, or safe to treat as such).
     * <p>
     * TODO each load starts with a clean safe scope in which additional
     * outers are not visible outside the loaded module.
     */
    private Object getValue(String fqName, boolean[] isConfinedPtr) {
        if ("*".equals(fqName)) {
            isConfinedPtr[0] = true;
            return this;
        } else if (fqName.endsWith(".*")) {
            isConfinedPtr[0] = true;
            return new PackageLoader(this, "import:", fqName);
        }
        //prefer a compiled one.
        StaticMaker result = getOptStaticMaker(fqName);
        if (null != result) {
            isConfinedPtr[0] = true;
            return result;
        }
        //XXX todo: look for E prefix as package
        Twine eSource = optESource(fqName);
        if (null != eSource) {
            EExpr eExpr = (EExpr)EParser.run(eSource);
            //XXX Once we have the :DeepFrozen auditor, we should detect
            //whether this object passes this auditor.
            isConfinedPtr[0] = false;

            //The fqnPrefix for the loaded defs has this fqName as its outer
            //"class".
            return myEvaluator.eval(eExpr, mySafeScope.diverge(fqName + "$"));
        }
        T.fail(fqName + " not found");
        return null; //make compiler happy
    }

    /**
     *
     */
    public Object get(String name) {
        return getLocalSlot(name).getValue();
    }

    /**
     * Must handle cyclic imports
     */
    public Slot getLocalSlot(String fqName) {
//System.err.println("LoaderImpl.getting: " + fqName);
        Slot result;
        synchronized (myAlreadyImported) {
            result = (Slot)myAlreadyImported.get(fqName, null);
        }
        if (null != result) {
            //XXX Once we detect that an emaker is DeepFrozen and cache it for
            // longer, we need to also somehow check if a later ESource is
            // available, and, if so, use it and (perhaps?) upgrade
            // old instances.  Since we don't yet test emaker confinement, so
            // we can't yet cache them for longer than it takes to resolve a
            // cycle (one top-level import: request), this isn't yet an
            // issue.
            //XXX Since we found it, it must either be there to resolve a
            // cycle, or it is itself DeepFrozen.
            return result;
        }
        Object[] promise = Ref.promise();
        Ref ref = (Ref)promise[0];
        Resolver resolver = (Resolver)promise[1];

        result = FinalSlotMaker.THE_ONE.makeSlot(ref, null);
        synchronized (myAlreadyImported) {
            myAlreadyImported.put(fqName, result, true);
        }
        Object value;
        //start with it set to false, so we'll also remove fqName if
        //getValue() throws
        boolean[] keep = { false };
        try {
            value = getValue(fqName, keep);
        } finally {
            if (! keep[0]) {
                //keep[0] says that the stored association is itself
                //DeepFrozen.  If not, remove it.
                synchronized (myAlreadyImported) {
                    myAlreadyImported.removeKey(fqName, true);
                }
            }
        }
        resolver.resolve(value);
        return result;
    }

    /**
     *
     */
    public void __printOn(TextWriter out) throws IOException {
        out.print("<import:*>");
    }
}

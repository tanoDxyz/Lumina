//
// Created by syed tanveer hussain on 07/08/2026.
//

#ifndef PROJECT_BUILDER_H
#define PROJECT_BUILDER_H
#include "lumina/core/VNode.h"

#include <vector>

namespace lumina::core {
    // Implemented by a container mid-construction (Row/Column/Card's
    // Props+lambda constructor overload) so children built inside its
    // body can attach themselves without an explicit addChild() call --
    // see BuilderScope and registerWithCurrentParent() below for the
    // other half of the mechanism.
    class ChildRegistrar {
        public:
            virtual ~ChildRegistrar() = default;
            virtual void registerChild(VNode child) = 0;
    };

    namespace detail {
        // The stack of "currently being built" containers. Deliberately
        // a plain global, not a thread_local: Lumina's entire render
        // pipeline already runs on a single thread (the uWS event loop
        // -- see State<T>'s own threading note), and a thread_local here
        // would just paper over a concurrency bug introduced elsewhere
        // rather than genuinely support multi-threaded tree building.
        inline std::vector<ChildRegistrar*>& parentStack() {
            static std::vector<ChildRegistrar*> stack;
            return stack;
        }
    } // namespace detail

    // RAII guard: pushes `registrar` as the current parent for the
    // duration of this scope, pops it on destruction -- including when
    // unwinding from an exception thrown inside a builder body, so a
    // throw never leaves the parent stack corrupted for whatever runs
    // after it. Move-only would be pointless here (the guard's only job
    // is its own lifetime), so it's simplest to just forbid copying.
    class BuilderScope {
        public:
            explicit BuilderScope(ChildRegistrar& registrar) {
                detail::parentStack().push_back(&registrar);
            }
            ~BuilderScope() {
                detail::parentStack().pop_back();
            }
            BuilderScope(const BuilderScope&) = delete;
            BuilderScope& operator=(const BuilderScope&) = delete;
    };

    // Registers `child` with whatever container is currently being built
    // (the top of parentStack()), or does nothing if there isn't one.
    // Every widget's destructor calls this with its own build() output --
    // see e.g. Button.cpp's destructor -- which is what makes a bare
    // `Button("id", "label").setLabel("...")` statement, written inside a
    // Row/Column/Card's builder-lambda body, attach itself as a child
    // with no explicit addChild() call at all. Outside any active
    // BuilderScope (i.e. every widget built the traditional, explicit
    // way -- `Button b(...); auto node = b.build();`) this is a no-op,
    // which is what makes the whole mechanism purely additive: nothing
    // about existing code changes unless it opts into a builder body.
    //
    // @warning This mechanism assumes the widget being registered is a
    // bare temporary (or otherwise goes out of scope) while its intended
    // parent's BuilderScope is still active -- exactly the shape of
    // `Widget(...).setX().setY();` as its own statement inside a builder
    // lambda. Copying a widget, or keeping one alive past the builder
    // scope it was constructed under, risks registering more than once
    // or not at all; this is a deliberate scope limit on what the
    // mechanism supports, not a general-purpose reference-counted
    // ownership model.
    //
    // @warning A *named* local variable registers when it goes out of
    // scope, not at the line it's declared -- and C++ destroys locals in
    // reverse declaration order, at the *end* of their enclosing scope.
    // Inside one flat builder-lambda body, a named variable therefore
    // attaches *after* every bare-temporary statement that follows it in
    // source order, silently reordering the tree relative to what the
    // code visually suggests. Prefer a bare temporary with fluent
    // chaining (`Table("t", {...}).addRow(...).addRow(...);`) over
    // declaring, configuring, and leaving a named variable in scope --
    // see examples/full_demo.cpp's Table/ListView usage for the pattern.
    // If a named variable is unavoidable, wrap it in its own nested
    // block (`{ Table t("t", {...}); ...; }`) so it goes out of scope --
    // and therefore registers -- exactly where it appears in the code.
    inline void registerWithCurrentParent(VNode child) {
        auto& stack = detail::parentStack();
        if (!stack.empty()) {
            stack.back()->registerChild(std::move(child));
        }
    }

    // True while some Row/Column/Card's builder body is currently
    // executing -- not needed by ordinary widget code (which should just
    // always call registerWithCurrentParent() and let it no-op when
    // there's nothing to register with), but useful for anything that
    // wants to behave differently depending on whether it's inside a
    // builder body at all.
    inline bool hasActiveBuilderParent() {
        return !detail::parentStack().empty();
    }
} // core
// lumina

#endif //PROJECT_BUILDER_H

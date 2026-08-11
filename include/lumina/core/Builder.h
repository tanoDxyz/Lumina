//
// Created by syed tanveer hussain on 07/08/2026.
//

#ifndef PROJECT_BUILDER_H
#define PROJECT_BUILDER_H
#include "lumina/core/VNode.h"

#include <vector>

namespace lumina::core {
    // Implemented by a container mid-construction (Row/Column/Card's
    // Props+lambda constructor) so children built inside its body can
    // attach themselves without an explicit addChild() call.
    class ChildRegistrar {
        public:
            virtual ~ChildRegistrar() = default;
            virtual void registerChild(VNode child) = 0;
    };

    namespace detail {
        // Stack of "currently being built" containers. A plain global,
        // not thread_local -- the render pipeline runs on a single
        // thread (the uWS event loop), so there's no need for per-thread
        // state.
        //
        // An entry can be `nullptr` (see SuppressAutoRegister below),
        // meaning "ignore any real parent scope further down the stack."
        // registerWithCurrentParent() and hasActiveBuilderParent() both
        // check the top entry for null.
        inline std::vector<ChildRegistrar*>& parentStack() {
            static std::vector<ChildRegistrar*> stack;
            return stack;
        }
    } // namespace detail

    // RAII guard: pushes `registrar` as the current parent for this
    // scope, pops it on destruction -- including when unwinding from an
    // exception, so the parent stack never ends up corrupted. Copying is
    // forbidden since the guard's only job is its own lifetime.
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

    // RAII guard: makes registerWithCurrentParent() a no-op for this
    // scope, regardless of any real BuilderScope active further down the
    // stack.
    //
    // Why it's needed: a helper function that builds a subtree the
    // traditional way (named locals, explicit .addChild(), an explicit
    // `return root.build();`) would otherwise auto-register a spurious
    // second copy of its own locals into whatever DSL scope happens to
    // be active when it's *called* -- not when it's written. The same
    // function is safe called from top-level and broken called from
    // inside another builder body. Use this guard at the top of such a
    // helper:
    //
    //   lumina::core::VNode buildSomeSubtree(...) {
    //       lumina::core::SuppressAutoRegister noAuto;
    //       Column root("...");
    //       root.addChild(...);
    //       return root.build();
    //   }
    //
    // Nests correctly: an inner guard just pushes another `nullptr` and
    // restores the outer state on destruction.
    class SuppressAutoRegister {
        public:
            SuppressAutoRegister() { detail::parentStack().push_back(nullptr); }
            ~SuppressAutoRegister() { detail::parentStack().pop_back(); }
            SuppressAutoRegister(const SuppressAutoRegister&) = delete;
            SuppressAutoRegister& operator=(const SuppressAutoRegister&) = delete;
    };

    // Registers `child` with whatever container is currently being built
    // (the top of parentStack()), or does nothing if there isn't one.
    // Every widget's destructor calls this with its own build() output,
    // which is what lets a bare `Button("id", "label").setLabel("...")`
    // statement inside a Row/Column/Card builder body attach itself as a
    // child with no explicit addChild() call. Outside any active
    // BuilderScope this is a no-op, so the mechanism is purely additive.
    //
    // @warning Assumes the widget being registered is a bare temporary
    // (or otherwise goes out of scope) while its intended parent's
    // BuilderScope is still active. Copying a widget, or keeping one
    // alive past that scope, risks double-registering or not
    // registering at all. A helper that builds and returns a subtree the
    // traditional way should use a SuppressAutoRegister guard instead
    // (see above) so it's safe to call from anywhere.
    //
    // @warning A *named* local registers when it goes out of scope, not
    // where it's declared -- and C++ destroys locals in reverse
    // declaration order, at the end of their enclosing scope. Inside one
    // flat builder-lambda body, a named variable therefore attaches
    // *after* any bare-temporary statements that follow it in source
    // order. Prefer a bare temporary with fluent chaining
    // (`Table("t", {...}).addRow(...).addRow(...);`) over a named
    // variable left in scope. If a named variable is unavoidable, wrap
    // it in its own block so it goes out of scope where it appears.
    inline void registerWithCurrentParent(VNode child) {
        auto& stack = detail::parentStack();
        if (!stack.empty() && stack.back() != nullptr) {
            stack.back()->registerChild(std::move(child));
        }
    }

    // True while some Row/Column/Card's builder body is executing.
    // Ordinary widget code doesn't need this -- just call
    // registerWithCurrentParent() and let it no-op when there's nothing
    // to register with. False while a SuppressAutoRegister guard is
    // active.
    inline bool hasActiveBuilderParent() {
        auto& stack = detail::parentStack();
        return !stack.empty() && stack.back() != nullptr;
    }
} // core
// lumina

#endif //PROJECT_BUILDER_H

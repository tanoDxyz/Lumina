// Shared by every per-widget example in examples/ (see examples/README.md):
// each one defines two functions of the same shape -- run<Widget>Dsl and
// run<Widget>Explicit -- building and serving the exact same demo two
// different ways, and a one-line main() that hands both to
// runWithStyleFlag() below to pick between them.
//
// Lives in its own header instead of being copy-pasted into every widget
// file because the dispatch logic is genuinely fiddly in one specific way:
// ConfigLoader::load(argc, argv) throws std::invalid_argument on any
// argument it doesn't recognize (see ConfigLoader.cpp's mergeFromArgs), and
// `--style` means nothing to it -- it's not a server setting, it's which
// of *this file's* two functions to run, decided before any Server exists.
// So `--style` has to be read out of argv and then stripped before the
// remainder is forwarded to whichever run*() function gets called, which in
// turn passes it straight on to ConfigLoader::load exactly as main.cpp
// does. Getting that forwarding right (argv[0] preserved, the rest
// re-packed into a `char**` backed by storage that outlives the call) is
// exactly the kind of thing worth writing once and reusing, not repeating
// with the chance of a subtly different bug in each of 25 files.
#ifndef LUMINA_EXAMPLES_EXAMPLE_CLI_H
#define LUMINA_EXAMPLES_EXAMPLE_CLI_H

#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace lumina::examples {
    // Both run*() functions below have this exact signature -- the same
    // one main(int, char**) itself has -- so a plain function pointer
    // (no captures needed) is enough; there's no std::function overhead
    // or lambda-capture lifetime to think about.
    using ExampleEntryPoint = int (*)(int, char**);

    // Reads a `--style=dsl` / `--style=explicit` flag out of argv (default:
    // dsl if the flag is absent entirely -- an example is still runnable
    // without knowing this flag exists at all), strips it out, and calls
    // whichever of `runDsl`/`runExplicit` was selected with the *remaining*
    // argv -- untouched otherwise, so every other flag (--port,
    // --log-level, ...) reaches ConfigLoader::load exactly as if `--style`
    // had never been there. A value other than exactly `dsl`/`explicit`
    // (e.g. a typo'd `--style=explict`) is deliberately *not* silently
    // treated as "absent": since only an exact `--style=dsl`/
    // `--style=explicit` match is stripped, anything else is left in the
    // forwarded argv and rejected by ConfigLoader::load's own "unrecognized
    // argument" check -- failing loudly beats silently running the
    // opposite style from the one actually requested.
    //
    // Also the one place that wraps the whole call in a
    // try/catch(std::exception) and prints `fatal: ...`, matching
    // main.cpp's own top-level handling -- so every widget example's
    // main() reduces to a single line.
    inline int runWithStyleFlag(
        int argc, char** argv, ExampleEntryPoint runDsl, ExampleEntryPoint runExplicit) {
        bool useExplicit = false;

        // `storage` owns the actual characters; `forwardedArgv` points into
        // it. They have to be two separate containers -- a
        // vector<std::string> reallocating while forwardedArgv already
        // holds pointers into its old buffer would leave those pointers
        // dangling, so all of `storage` is filled in first, in the loop
        // below, before anything takes its `.data()`.
        std::vector<std::string> storage;
        storage.reserve(static_cast<std::size_t>(argc));
        for (int i = 1; i < argc; ++i) {
            const std::string_view arg = argv[i];
            if (arg == "--style=explicit") {
                useExplicit = true;
            } else if (arg == "--style=dsl") {
                useExplicit = false;
            } else {
                storage.emplace_back(arg);
            }
        }

        std::vector<char*> forwardedArgv;
        forwardedArgv.reserve(storage.size() + 1);
        forwardedArgv.push_back(argv[0]);
        for (auto& arg : storage) forwardedArgv.push_back(arg.data());

        const auto forwardedArgc = static_cast<int>(forwardedArgv.size());
        try {
            return useExplicit
                ? runExplicit(forwardedArgc, forwardedArgv.data())
                : runDsl(forwardedArgc, forwardedArgv.data());
        } catch (const std::exception& error) {
            std::cerr << "fatal: " << error.what() << "\n";
            return 1;
        }
    }
} // namespace lumina::examples

#endif // LUMINA_EXAMPLES_EXAMPLE_CLI_H

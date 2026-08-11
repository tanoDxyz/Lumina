// Shared by every per-widget example in examples/: each one defines two
// functions of the same shape -- run<Widget>Dsl and run<Widget>Explicit --
// and a one-line main() that hands both to runWithStyleFlag() below to
// pick between them.
//
// Lives in its own header rather than being copy-pasted everywhere
// because the dispatch is fiddly: `--style` isn't a server setting, it's
// which of *this file's* two functions to run, decided before any Server
// exists, but ConfigLoader::load(argc, argv) throws on any argument it
// doesn't recognize. So `--style` has to be stripped out of argv before
// the rest is forwarded, and getting the forwarding right (argv[0]
// preserved, the rest re-packed into a `char**` backed by storage that
// outlives the call) is worth writing once, not repeating in every file.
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

    // Reads a `--style=dsl`/`--style=explicit` flag out of argv (default:
    // dsl), strips it, and calls whichever of `runDsl`/`runExplicit` was
    // selected with the remaining argv untouched, so every other flag
    // reaches ConfigLoader::load exactly as if `--style` had never been
    // there. A typo'd value (e.g. `--style=explict`) isn't silently
    // treated as absent -- only an exact match is stripped, so anything
    // else is left in the forwarded argv and rejected by ConfigLoader's
    // own "unrecognized argument" check.
    //
    // Also wraps the call in try/catch(std::exception) and prints
    // `fatal: ...`, matching main.cpp's own handling, so every example's
    // main() reduces to one line.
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

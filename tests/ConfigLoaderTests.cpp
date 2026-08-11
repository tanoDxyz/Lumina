#include "lumina/config/ConfigLoader.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <vector>

using lumina::config::ConfigLoader;

namespace {
    // Builds an argv-shaped array from plain strings, always including a
    // fake argv[0] (ignored by ConfigLoader::load(), same as a real one)
    // and --static-root=. so ServerConfig::validate()'s "staticRoot must
    // exist" check never fails for reasons unrelated to whatever a given
    // test is actually checking -- "." always exists, whatever the test
    // binary's own working directory happens to be.
    class FakeArgs {
        public:
            explicit FakeArgs(std::vector<std::string> args) : args_(std::move(args)) {
                argvStorage_.push_back(const_cast<char*>("lumina_tests"));
                argvStorage_.push_back(const_cast<char*>("--static-root=."));
                for (auto& arg : args_) argvStorage_.push_back(arg.data());
            }
            int argc() { return static_cast<int>(argvStorage_.size()); }
            char** argv() { return argvStorage_.data(); }

        private:
            std::vector<std::string> args_;
            std::vector<char*> argvStorage_;
    };

    // Writes `content` to a uniquely-named temp file and removes it again
    // once the returned guard goes out of scope -- so a failed CHECK
    // partway through a test still cleans up rather than leaking a stray
    // file into the temp directory.
    class TempConfigFile {
        public:
            explicit TempConfigFile(const std::string& content) {
                path_ = std::filesystem::temp_directory_path() /
                        ("lumina_test_config_" + std::to_string(std::rand()) + ".json");
                std::ofstream(path_) << content;
            }
            ~TempConfigFile() { std::filesystem::remove(path_); }
            std::string flag() const { return "--config=" + path_.string(); }

        private:
            std::filesystem::path path_;
    };
} // namespace

TEST_CASE("ConfigLoader: a negative --max-upload-bytes is rejected, not silently wrapped", "[configloader]") {
    // Regression test: std::stoull("-1") used to parse successfully and
    // wrap to ~18 exabytes (two's-complement), silently defeating the
    // upload-size cap instead of failing loudly.
    FakeArgs args({"--max-upload-bytes=-1"});
    CHECK_THROWS_AS(ConfigLoader::load(args.argc(), args.argv()), std::invalid_argument);
}

TEST_CASE("ConfigLoader: --max-upload-bytes=0 is rejected", "[configloader]") {
    FakeArgs args({"--max-upload-bytes=0"});
    CHECK_THROWS_AS(ConfigLoader::load(args.argc(), args.argv()), std::invalid_argument);
}

TEST_CASE("ConfigLoader: a valid --max-upload-bytes is accepted", "[configloader]") {
    FakeArgs args({"--max-upload-bytes=1000"});
    const auto config = ConfigLoader::load(args.argc(), args.argv());
    CHECK(config.maxUploadBytes == 1000);
}

TEST_CASE("ConfigLoader: a malformed --tick-ms names the flag in its error", "[configloader]") {
    // Regression test: this used to throw std::stoll's own generic
    // "stoll" text with no indication of which flag was the problem.
    FakeArgs args({"--tick-ms=notanumber"});
    try {
        ConfigLoader::load(args.argc(), args.argv());
        FAIL("expected std::invalid_argument");
    } catch (const std::invalid_argument& error) {
        CHECK(std::string(error.what()).find("--tick-ms") != std::string::npos);
    }
}

TEST_CASE("ConfigLoader: an out-of-range JSON port is rejected, not silently truncated", "[configloader]") {
    // Regression test: nlohmann's numeric get<uint16_t>() is a bare
    // static_cast with no range check, so "port": 99999 used to silently
    // become 34463 and "port": -1 used to silently become 65535, both
    // passing validate() unnoticed since it only checked port == 0.
    TempConfigFile file(R"({"port": 99999})");
    FakeArgs args({file.flag()});
    CHECK_THROWS_AS(ConfigLoader::load(args.argc(), args.argv()), std::invalid_argument);
}

TEST_CASE("ConfigLoader: a negative JSON port is rejected", "[configloader]") {
    TempConfigFile file(R"({"port": -1})");
    FakeArgs args({file.flag()});
    CHECK_THROWS_AS(ConfigLoader::load(args.argc(), args.argv()), std::invalid_argument);
}

TEST_CASE("ConfigLoader: a JSON field with the wrong type throws a clear, config-aware message",
          "[configloader]") {
    // Regression test: a type mismatch (e.g. "host" as a number) used to
    // reach the caller as nlohmann's own raw type_error text, with no
    // mention of which config file was at fault.
    TempConfigFile file(R"({"host": 12345})");
    FakeArgs args({file.flag()});
    try {
        ConfigLoader::load(args.argc(), args.argv());
        FAIL("expected std::invalid_argument");
    } catch (const std::invalid_argument& error) {
        const std::string message = error.what();
        CHECK(message.find("invalid field") != std::string::npos);
    }
}

TEST_CASE("ConfigLoader: a valid JSON config loads correctly", "[configloader]") {
    TempConfigFile file(R"({"port": 9999, "logLevel": "warn"})");
    FakeArgs args({file.flag()});
    const auto config = ConfigLoader::load(args.argc(), args.argv());
    CHECK(config.port == 9999);
    CHECK(config.logLevel == "warn");
}

TEST_CASE("ConfigLoader: CLI flags override the JSON config file", "[configloader]") {
    TempConfigFile file(R"({"port": 9999})");
    FakeArgs args({file.flag(), "--port=7777"});
    const auto config = ConfigLoader::load(args.argc(), args.argv());
    CHECK(config.port == 7777);
}

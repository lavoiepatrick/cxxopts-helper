# cxxopts-helper

A lightweight, header-only C++20/23 wrapper around [`cxxopts`](https://github.com/jarro2783/cxxopts) that eliminates CLI boilerplate by binding command-line options directly to struct fields and loading defaults from `.args` and YAML config files.

## Features

- **Direct Struct Binding:** Bind `cxxopts` options straight to struct members (`int`, `double`, `bool`, `std::string`, `std::optional<T>`, `std::vector<T>`) with automatic required vs. defaulted detection.
- **Extended Type Parsers:** Built-in `cxxopts::values` support for `std::filesystem::path`, `std::chrono::year_month_day`, `std::chrono::system_clock::time_point`, and `std::chrono::seconds`.
- **Config File Overrides:** Automatically loads `<executable>.args`, `<executable>.yaml`, or `<executable>.yml` (or an explicit `--config` file via optional `fkYAML`), while letting CLI `argc`/`argv` flags take precedence.
- **Header-Only & CMake Ready:** Single header (`<cxxopts_helper/CxxoptsHelper.h>`) with `cxxopts_helper::cxxopts_helper` CMake target and `find_package` support.

## CMake Usage

```cmake
find_package(cxxopts REQUIRED)
find_package(cxxopts_helper REQUIRED)

target_link_libraries(your_target PRIVATE
    cxxopts::cxxopts
    cxxopts_helper::cxxopts_helper
)
```

## Example

```cpp
#include <cstdlib>
#include <iostream>
#include <optional>
#include <string>
#include <cxxopts_helper/CxxoptsHelper.h>

struct Config {
    std::string input;                  // required (no default value)
    int threads = 4;                    // optional (has default value)
    std::optional<std::string> output;  // optional
    bool verbose = false;
    bool help = false;
};

int main(int argc, const char** argv) {
    Config cfg;
    cxxopts::Options opts("myapp", "Example application");

    cxxopts_helper::Binder binder(opts, {
        {"i,input",   "Input file (required)", cfg.input},
        {"t,threads", "Worker threads",        cfg.threads},
        {"o,output",  "Output file",           cfg.output},
        {"v,verbose", "Verbose output",        cfg.verbose},
        {"h,help",    "Show help",             cfg.help},
    });

    binder.parse(argc, argv);

    if (cfg.help) {
        binder.showHelp();
        return EXIT_SUCCESS;
    }

    std::cout << "input=" << cfg.input
              << " threads=" << cfg.threads
              << " output=" << cfg.output.value_or("<stdout>")
              << " verbose=" << std::boolalpha << cfg.verbose << "\n";

    return EXIT_SUCCESS;
}
```

### Automatic Config Overrides

When `binder.parse(argc, argv)` runs without an explicit config flag, it automatically looks for `<executable_name>.args`, `<executable_name>.yaml`, or `<executable_name>.yml` next to the executable and applies them as default values before applying CLI flags.

## License

MIT — see [LICENSE](LICENSE).

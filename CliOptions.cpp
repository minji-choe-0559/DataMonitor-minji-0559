#include "CliOptions.h"

#include <string>

CliOptions parseCliOptions(int argc, char** argv) {
    CliOptions options;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--data-file" && i + 1 < argc) {
            options.dataFile = argv[++i];
        } else if (arg == "--list") {
            options.showList = true;
        } else if (arg == "--summary") {
            options.showSummary = true;
        }
    }

    if (!options.showList && !options.showSummary) {
        options.showList = true;
        options.showSummary = true;
    }

    return options;
}

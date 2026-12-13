#pragma once

// Command line interface for batch conversions (D1GraphicsTool convert ...)
namespace Cli {

// Whether the arguments request the command line interface instead of the GUI
bool isCliInvocation(int argc, char *argv[]);

// Runs the command line interface, returns the process exit code
int run(int argc, char *argv[]);

} // namespace Cli

#pragma once

#include <string_view>

// Ends this program in the way that `kind` names, and leaves a log about it. The tests start it as a program of its own.
int EndBadly(std::string_view kind);

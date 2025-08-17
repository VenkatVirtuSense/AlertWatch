#pragma once

#include <QStringList>

namespace DeltaDownloader {

int run (QStringList args);

// Runs tests that may write to the filesystem
// Returns 0 on success, non-zero on failure
// Failed tests may leave files in the filesystem for debugging.

int test ();

}

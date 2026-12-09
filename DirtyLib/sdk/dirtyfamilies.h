#pragma once

// Resolve these optional exports from DirtyLib.dll after dirtyLib() succeeds.
// The receiver installs its own specification reader before registering an alias.
// Returns one for a matching repeat registration, zero for an unsupported build or conflict.
using DirtyRegisterNativeFamilyV1 = int (*)(const char* item, const char* family);
// In a family's reader this returns the stable item ID of the current delivery
// or a saved placement. A null result selects the ordinary stock reader.
using DirtyNativeFamilyVariantV1 = const char* (*)(const char* family, void* placement);

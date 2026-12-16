/* Copyright (c) 2021 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "chrome/installer/util/google_update_constants.h"

#include "brave/components/brave_origin/buildflags/buildflags.h"

#define kChromeUpgradeCode kChromeUpgradeCode_Unused
#define kGoogleUpdateUpgradeCode kGoogleUpdateUpgradeCode_Unused
#define kGoogleUpdateSetupExe kGoogleUpdateSetupExe_Unused
#define kRegPathClients kRegPathClients_Unused
#define kRegPathClientState kRegPathClientState_Unused
#define kRegPathClientStateMedium kRegPathClientStateMedium_Unused
#define kRegPathGoogleUpdate kRegPathGoogleUpdate_Unused

#include <chrome/installer/util/google_update_constants.cc>

#undef kChromeUpgradeCode
#undef kGoogleUpdateUpgradeCode
#undef kGoogleUpdateSetupExe
#undef kRegPathClients
#undef kRegPathClientState
#undef kRegPathClientStateMedium
#undef kRegPathGoogleUpdate

namespace google_update {

// kChromeUpgradeCode is browser-specific to allow side-by-side installation.
#if BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)
const wchar_t kChromeUpgradeCode[] = L"{09EB79FB-531A-45FA-AD69-C60298B4C862}";
#else
const wchar_t kChromeUpgradeCode[] = L"{7A1EBA79-FF5A-4174-A82B-71A20C1DFA22}";
#endif

// Updater constants are shared between Brave Browser and Brave Origin since
// they use the same updater infrastructure.
const wchar_t kGoogleUpdateUpgradeCode[] =
    L"{802DE2FC-9E8F-4CD7-A922-18038878BBAC}";
const wchar_t kGoogleUpdateSetupExe[] = L"RavenUpdateSetup.exe";
const wchar_t kRegPathClients[] = L"Software\\RavenSoftware\\Update\\Clients";
const wchar_t kRegPathClientState[] =
    L"Software\\RavenSoftware\\Update\\ClientState";
const wchar_t kRegPathClientStateMedium[] =
    L"Software\\RavenSoftware\\Update\\ClientStateMedium";
const wchar_t kRegPathGoogleUpdate[] = L"Software\\RavenSoftware\\Update";

}  // namespace google_update

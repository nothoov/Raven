/* Copyright (c) 2024 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/components/brave_origin/buildflags/buildflags.h"

namespace gcapi_internals {

#if !defined(RAVEN_USE_OMAHA)
const wchar_t kChromeRegClientsKey[] = L"Software\\Raven-Browser";
const wchar_t kChromeRegClientStateKey[] = L"Software\\Raven-Browser";
#elif BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)
const wchar_t kChromeRegClientsKey[] =
    L"Software\\RavenSoftware\\Update\\Clients\\"
    L"{09EB79FB-531A-45FA-AD69-C60298B4C862}";
const wchar_t kChromeRegClientStateKey[] =
    L"Software\\RavenSoftware\\Update\\ClientState\\"
    L"{09EB79FB-531A-45FA-AD69-C60298B4C862}";
#else
const wchar_t kChromeRegClientsKey[] =
    L"Software\\RavenSoftware\\Update\\Clients\\"
    L"{7A1EBA79-FF5A-4174-A82B-71A20C1DFA22}";
const wchar_t kChromeRegClientStateKey[] =
    L"Software\\RavenSoftware\\Update\\ClientState\\"
    L"{7A1EBA79-FF5A-4174-A82B-71A20C1DFA22}";
#endif  // BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)

}  // namespace gcapi_internals

#include <chrome/installer/gcapi/google_update_util.cc>

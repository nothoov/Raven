/* Copyright (c) 2024 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/components/brave_origin/buildflags/buildflags.h"

namespace chrome_launcher_support {
namespace {

// Brave Update registry settings.
const wchar_t kInstallationRegKey[] =
    L"Software\\RavenSoftware\\Update\\ClientState";

// Copied from brave/chromium_src/chrome/install_static/chromium_install_modes.h
#if BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)
const wchar_t kBrowserAppGuid[] = L"{09EB79FB-531A-45FA-AD69-C60298B4C862}";
const wchar_t kSxSBrowserAppGuid[] = L"{7F290450-7A3C-4303-92DF-976E4E60D302}";
#else
const wchar_t kBrowserAppGuid[] = L"{7A1EBA79-FF5A-4174-A82B-71A20C1DFA22}";
const wchar_t kSxSBrowserAppGuid[] = L"{5234F532-5D32-4D48-B452-CEA56D03762D}";
#endif  // BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)

// Copied from util_constants.cc.
const wchar_t kChromeExe[] = L"raven.exe";

}  // namespace
}  // namespace chrome_launcher_support

#include <chrome/installer/launcher_support/chrome_launcher_support.cc>

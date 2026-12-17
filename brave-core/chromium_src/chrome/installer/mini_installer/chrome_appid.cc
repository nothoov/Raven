/* Copyright (c) 2018 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/components/brave_origin/buildflags/buildflags.h"
#include "chrome/installer/mini_installer/appid.h"

namespace google_update {

#if defined(RAVEN_USE_OMAHA)
#if BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)
// Brave Origin uses separate app GUIDs from Brave Browser to allow
// side-by-side installation and independent update infrastructure.
const wchar_t kAppGuid[] = L"{09EB79FB-531A-45FA-AD69-C60298B4C862}";
const wchar_t kBetaAppGuid[] = L"{A8F9B101-55B6-4EFD-8047-A3F4A97C7747}";
const wchar_t kDevAppGuid[] = L"{9109B66C-2304-4EDE-8ABC-2723652F0A91}";
const wchar_t kSxSAppGuid[] = L"{7F290450-7A3C-4303-92DF-976E4E60D302}";
#else
const wchar_t kAppGuid[] = L"{7A1EBA79-FF5A-4174-A82B-71A20C1DFA22}";
const wchar_t kBetaAppGuid[] = L"{AD11EABA-524C-4EB3-A6D1-84D9D984D917}";
const wchar_t kDevAppGuid[] = L"{BE3CBBFF-2856-4613-930F-C48FECA956DF}";
const wchar_t kSxSAppGuid[] = L"{5234F532-5D32-4D48-B452-CEA56D03762D}";
#endif  // BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)
#else
const wchar_t kAppGuid[] = L"";
#endif

}  // namespace google_update

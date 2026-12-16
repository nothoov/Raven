/* Copyright (c) 2020 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

// Brand-specific types and constants for Google Chrome.

#ifndef BRAVE_CHROMIUM_SRC_CHROME_INSTALL_STATIC_CHROMIUM_INSTALL_MODES_H_
#define BRAVE_CHROMIUM_SRC_CHROME_INSTALL_STATIC_CHROMIUM_INSTALL_MODES_H_

#include <stdlib.h>

#include <array>

#include "brave/components/brave_origin/buildflags/buildflags.h"
#include "chrome/app/chrome_dll_resource.h"
#include "chrome/common/chrome_icon_resources_win.h"
#include "chrome/install_static/install_constants.h"

namespace install_static {

// Brand-specific constants and install modes for Brave.

// The brand-specific company name to be included as a component of the install
// and user data directory paths. May be empty if no such dir is to be used.
inline constexpr wchar_t kCompanyPathName[] = L"RavenSoftware";

// The brand-specific product name to be included as a component of the install
// and user data directory paths.
#if defined(OFFICIAL_BUILD)
#if BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)
// Brave Origin uses "Brave-Origin" instead of "Brave-Browser" to allow
// side-by-side installation with Brave Browser.
inline constexpr wchar_t kProductPathName[] = L"Raven-Origin";
#else
inline constexpr wchar_t kProductPathName[] = L"Raven-Browser";
#endif  // BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)
#else
// If you change this, then you also need to change occurrences of this string
// in mini_installer_constants.cc.
inline constexpr wchar_t kProductPathName[] = L"Raven-Browser";
#endif

// The brand-specific safe browsing client name.
inline constexpr char kSafeBrowsingName[] = "chromium";

// Note: This list of indices must be kept in sync with the brand-specific
// resource strings in chrome/installer/util/prebuild/create_string_rc.
enum InstallConstantIndex {
#if defined(OFFICIAL_BUILD)
  STABLE_INDEX,
  BETA_INDEX,
  DEV_INDEX,
  NIGHTLY_INDEX,
#else
  DEVELOPER_INDEX,
#endif
  NUM_INSTALL_MODES,
};

#if defined(OFFICIAL_BUILD)

// This is overriding the upstream value and shouldn't be undef'ed
// CHROMIUM_SRC_NOLINT
#define CHROMIUM_INDEX STABLE_INDEX

// Regarding the install switch, use the same values that are in
// chrome/installer/mini_installer/configuration.cc
#if BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)
// Brave Origin uses separate identifiers from Brave Browser to allow
// side-by-side installation and independent update infrastructure.
inline constexpr auto kInstallModes = std::to_array<InstallConstants>({
    // The primary install mode for stable Brave Origin.
    {
        .size = sizeof(InstallConstants),
        .index = STABLE_INDEX,  // The first mode is for stable/beta/dev.
        .install_switch =
            "",  // No install switch for the primary install mode.
        .install_suffix =
            L"",  // Empty install suffix - "Origin" is in kProductPathName.
        .logo_suffix = L"",  // No logo suffix for the primary install mode.
        .app_guid = L"{09EB79FB-531A-45FA-AD69-C60298B4C862}",
        .base_app_name = L"Raven Origin",         // A distinct base_app_name.
        .base_app_id = L"RavenOrigin",            // A distinct base_app_id.
        .browser_prog_id_prefix = L"RavenOHTML",  // Browser ProgID prefix.
        .browser_prog_id_description =
            L"Raven Origin HTML Document",  // Browser ProgID description.
        .direct_launch_url_scheme = "raven-origin",
        .pdf_prog_id_prefix = L"RavenOPDF",  // PDF ProgID prefix.
        .pdf_prog_id_description =
            L"Raven Origin PDF Document",  // PDF ProgID description.
        .active_setup_guid =
            L"{09EB79FB-531A-45FA-AD69-C60298B4C862}",  // Active Setup GUID.
        .toast_activator_clsid = {0x6DDC37A5,0x4B7C,0x476F,{0xBC,0x52,0xF2,0xD5,0x38,0xCC,0x61,0xEB}},  // Toast activator CLSID.
        .elevator_clsid = {0x68938560,0xD212,0x48B2,{0x80,0xFB,0xBB,0xA2,0xDA,0x71,0xDC,0xC9}},  // Elevator CLSID.
        .elevator_iid = {0x2B3C4D5E,0x9B67,0x46C0,{0xB3,0x29,0x3A,0x1D,0x1D,0x75,0x12,0x58}},
        .default_channel_name = L"",  // The empty string means "stable".
        .channel_strategy = ChannelStrategy::FLOATING,
        .supports_system_level = true,  // Supports system-level installs.
        .supports_set_as_default_browser =
            true,  // Supports in-product set as default browser UX.
        .app_icon_resource_index =
            icon_resources::kApplicationIndex,  // App icon resource index.
        .app_icon_resource_id = IDR_MAINFRAME,  // App icon resource id.
        .sandbox_sid_prefix =
            L"S-1-15-2-1941127513-2374863891-1051178141-157820919-3877654552-"
            L"934012153-",  // App container sid prefix for sandbox.
    },
    // A secondary install mode for Brave Origin Beta
    {
        .size = sizeof(InstallConstants),
        .index = BETA_INDEX,  // The mode for the side-by-side beta channel.
        .install_switch = "chrome-beta",  // Install switch.
        .install_suffix = L"-Beta",       // Install suffix.
        .logo_suffix = L"Beta",           // Logo suffix.
        .app_guid =
            L"{A8F9B101-55B6-4EFD-8047-A3F4A97C7747}",  // A distinct app GUID.
        .base_app_name = L"Raven Origin Beta",     // A distinct base_app_name.
        .base_app_id = L"RavenOriginBeta",         // A distinct base_app_id.
        .browser_prog_id_prefix = L"RavenOBHTML",  // Browser ProgID prefix.
        .browser_prog_id_description =
            L"Raven Origin Beta HTML Document",  // Browser ProgID description.
        .direct_launch_url_scheme = "raven-origin-beta",
        .pdf_prog_id_prefix = L"RavenOBPDF",  // PDF ProgID prefix.
        .pdf_prog_id_description =
            L"Raven Origin Beta PDF Document",  // PDF ProgID description.
        .active_setup_guid =
            L"{A8F9B101-55B6-4EFD-8047-A3F4A97C7747}",  // Active Setup GUID.
        .toast_activator_clsid = {0xEAC96126,0xD8A6,0x4C71,{0xB6,0xCF,0x45,0x18,0x55,0x23,0x72,0x9E}},  // Toast activator CLSID.
        .elevator_clsid = {0x1FFD7E27,0xADB7,0x4E69,{0x8F,0x10,0xB2,0x1B,0xFA,0x6F,0xF0,0x4C}},  // Elevator CLSID.
        .elevator_iid = {0x5E6F7A8B,0x94AA,0x4F84,{0x97,0x02,0x84,0x25,0x3C,0x03,0x7E,0x66}},
        .default_channel_name = L"beta",  // Forced channel name.
        .channel_strategy = ChannelStrategy::FIXED,
        .supports_system_level = true,  // Supports system-level installs.
        .supports_set_as_default_browser =
            true,  // Supports in-product set as default browser UX.
        .app_icon_resource_index =
            icon_resources::kBetaApplicationIndex,  // App icon resource index.
        .app_icon_resource_id = IDR_X005_BETA,      // App icon resource id.
        .sandbox_sid_prefix =
            L"S-1-15-2-1941127513-2374863891-1051178141-157820919-3877654552-"
            L"934012154-",  // App container sid prefix for sandbox.
    },
    // A secondary install mode for Brave Origin Dev
    {
        .size = sizeof(InstallConstants),
        .index = DEV_INDEX,  // The mode for the side-by-side dev channel.
        .install_switch = "chrome-dev",  // Install switch.
        .install_suffix = L"-Dev",       // Install suffix.
        .logo_suffix = L"Dev",           // Logo suffix.
        .app_guid =
            L"{9109B66C-2304-4EDE-8ABC-2723652F0A91}",  // A distinct app GUID.
        .base_app_name = L"Raven Origin Dev",      // A distinct base_app_name.
        .base_app_id = L"RavenOriginDev",          // A distinct base_app_id.
        .browser_prog_id_prefix = L"RavenODHTML",  // Browser ProgID prefix.
        .browser_prog_id_description =
            L"Raven Origin Dev HTML Document",  // Browser ProgID description.
        .direct_launch_url_scheme = "raven-origin-dev",
        .pdf_prog_id_prefix = L"RavenODPDF",  // PDF ProgID prefix.
        .pdf_prog_id_description =
            L"Raven Origin Dev PDF Document",  // PDF ProgID description.
        .active_setup_guid =
            L"{9109B66C-2304-4EDE-8ABC-2723652F0A91}",  // Active Setup GUID.
        .toast_activator_clsid = {0x5A7046D0,0x210E,0x4156,{0xA9,0x00,0xE8,0x77,0x8E,0x6C,0x43,0x4F}},  // Toast activator CLSID.
        .elevator_clsid = {0xEBF5E7F1,0x3C7F,0x43AB,{0xBA,0x71,0xB4,0xB4,0x19,0x3B,0xDA,0xC4}},  // Elevator CLSID.
        .elevator_iid = {0x8B9C0D1E,0x7BF2,0x4088,{0x96,0x82,0xEC,0x0E,0x3B,0x86,0x48,0x62}},
        .default_channel_name = L"dev",  // Forced channel name.
        .channel_strategy = ChannelStrategy::FIXED,
        .supports_system_level = true,  // Supports system-level installs.
        .supports_set_as_default_browser =
            true,  // Supports in-product set as default browser UX.
        .app_icon_resource_index =
            icon_resources::kDevApplicationIndex,  // App icon resource index.
        .app_icon_resource_id = IDR_X004_DEV,      // App icon resource id.
        .sandbox_sid_prefix =
            L"S-1-15-2-1941127513-2374863891-1051178141-157820919-3877654552-"
            L"934012155-",  // App container sid prefix for sandbox.
    },
    // A secondary install mode for Brave Origin SxS (nightly).
    {
        .size = sizeof(InstallConstants),
        .index =
            NIGHTLY_INDEX,  // The mode for the side-by-side nightly channel.
        .install_switch = "chrome-sxs",  // Install switch.
        .install_suffix = L"-Nightly",   // Install suffix.
        .logo_suffix = L"Canary",        // Logo suffix.
        .app_guid =
            L"{7F290450-7A3C-4303-92DF-976E4E60D302}",  // A distinct app GUID.
        .base_app_name = L"Raven Origin Nightly",  // A distinct base_app_name.
        .base_app_id = L"RavenOriginNightly",      // A distinct base_app_id.
        .browser_prog_id_prefix = L"RavenOSHTM",   // Browser ProgID prefix.
        .browser_prog_id_description =
            L"Raven Origin Nightly HTML Document",  // Browser ProgID
                                                    // description.
        .direct_launch_url_scheme = "raven-origin-nightly",
        .pdf_prog_id_prefix = L"RavenOSPDF",  // PDF ProgID prefix.
        .pdf_prog_id_description =
            L"Raven Origin Nightly PDF Document",  // PDF ProgID description.
        .active_setup_guid =
            L"{7F290450-7A3C-4303-92DF-976E4E60D302}",  // Active Setup GUID.
        .toast_activator_clsid = {0xB5A2C89C,0x49FE,0x463C,{0xB8,0x8B,0x5D,0xA7,0x6F,0x1B,0xB8,0x20}},  // Toast activator CLSID.
        .elevator_clsid = {0x4C43AD59,0x3EAB,0x42BD,{0xAA,0x90,0x01,0x56,0x00,0xAA,0x41,0x15}},  // Elevator CLSID.
        .elevator_iid = {0x1E2F3A4B,0x7005,0x4E79,{0x99,0xC6,0x7A,0xA8,0xB2,0x83,0x43,0xB4}},
        .default_channel_name = L"nightly",  // Forced channel name.
        .channel_strategy = ChannelStrategy::FIXED,
        .supports_system_level = true,  // Support system-level installs.
        .supports_set_as_default_browser =
            true,  // Support in-product set as default browser UX.
        .app_icon_resource_index =
            icon_resources::kSxSApplicationIndex,  // App icon resource index.
        .app_icon_resource_id = IDR_SXS,           // App icon resource id.
        .sandbox_sid_prefix =
            L"S-1-15-2-1941127513-2374863891-1051178141-157820919-3877654552-"
            L"934012156-",  // App container sid prefix for sandbox.
    },
});
#else   // !BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)
inline constexpr auto kInstallModes = std::to_array<InstallConstants>({
    // The primary install mode for stable Brave.
    {
        .size = sizeof(InstallConstants),
        .index = STABLE_INDEX,  // The first mode is for stable/beta/dev.
        .install_switch =
            "",  // No install switch for the primary install mode.
        .install_suffix =
            L"",  // Empty install_suffix for the primary install mode.
        .logo_suffix = L"",  // No logo suffix for the primary install mode.
        .app_guid = L"{7A1EBA79-FF5A-4174-A82B-71A20C1DFA22}",
        .base_app_name = L"Raven",               // A distinct base_app_name.
        .base_app_id = L"Raven",                 // A distinct base_app_id.
        .browser_prog_id_prefix = L"RavenHTML",  // Browser ProgID prefix.
        .browser_prog_id_description =
            L"Raven HTML Document",  // Browser ProgID description.
        .direct_launch_url_scheme = "raven-browser",
        .pdf_prog_id_prefix = L"RavenPDF",  // PDF ProgID prefix.
        .pdf_prog_id_description =
            L"Raven PDF Document",  // PDF ProgID description.
        .active_setup_guid =
            L"{7A1EBA79-FF5A-4174-A82B-71A20C1DFA22}",  // Active Setup GUID.
        .toast_activator_clsid = {0x8CE9B382,0x8B44,0x4C40,{0xBE,0x27,0x84,0xB4,0xEF,0x76,0xED,0x67}},  // Toast activator CLSID.
        .elevator_clsid = {0x9D037DFA,0x0E96,0x48F8,{0xA3,0x3B,0xB7,0xE8,0x78,0x6D,0x63,0x77}},  // Elevator CLSID.
        .elevator_iid = {0xF396861E,0xBEF5,0x41C3,{0x8C,0x08,0xA8,0xC1,0xD8,0x7F,0x2A,0xE9}},
        .default_channel_name = L"",  // The empty string means "stable".
        .channel_strategy = ChannelStrategy::FLOATING,
        .supports_system_level = true,  // Supports system-level installs.
        .supports_set_as_default_browser =
            true,  // Supports in-product set as default browser UX.
        .app_icon_resource_index =
            icon_resources::kApplicationIndex,  // App icon resource index.
        .app_icon_resource_id = IDR_MAINFRAME,  // App icon resource id.
        .sandbox_sid_prefix =
            L"S-1-15-2-1941127513-2374863891-1051178141-157820919-3877654552-"
            L"934012149-",  // App container sid prefix for sandbox.
    },
    // A secondary install mode for Brave Beta
    {
        .size = sizeof(InstallConstants),
        .index = BETA_INDEX,  // The mode for the side-by-side beta channel.
        .install_switch = "chrome-beta",  // Install switch.
        .install_suffix = L"-Beta",       // Install suffix.
        .logo_suffix = L"Beta",           // Logo suffix.
        .app_guid =
            L"{AD11EABA-524C-4EB3-A6D1-84D9D984D917}",  // A distinct app GUID.
        .base_app_name = L"Raven Beta",           // A distinct base_app_name.
        .base_app_id = L"RavenBeta",              // A distinct base_app_id.
        .browser_prog_id_prefix = L"RavenBHTML",  // Browser ProgID prefix.
        .browser_prog_id_description =
            L"Raven Beta HTML Document",  // Browser ProgID description.
        .direct_launch_url_scheme = "raven-browser-beta",
        .pdf_prog_id_prefix = L"RavenBPDF",  // PDF ProgID prefix.
        .pdf_prog_id_description =
            L"Raven Beta PDF Document",  // PDF ProgID description.
        .active_setup_guid =
            L"{AD11EABA-524C-4EB3-A6D1-84D9D984D917}",  // Active Setup GUID.
        .toast_activator_clsid = {0x94325F30,0x2C45,0x4C4E,{0xB4,0x8A,0xB4,0x2D,0xF1,0x68,0xAA,0xD8}},  // Toast activator CLSID.
        .elevator_clsid = {0x74FBDA34,0x7284,0x4081,{0xA8,0x5F,0x1F,0x6F,0xAA,0xED,0x8B,0xC6}},  // Elevator CLSID.
        .elevator_iid = {0x9EBAD7AC,0xA2C9,0x4EAA,{0x9C,0x2B,0xDB,0x8C,0x6D,0xF4,0x73,0x47}},
        .default_channel_name = L"beta",  // Forced channel name.
        .channel_strategy = ChannelStrategy::FIXED,
        .supports_system_level = true,  // Supports system-level installs.
        .supports_set_as_default_browser =
            true,  // Supports in-product set as default browser UX.
        .app_icon_resource_index =
            icon_resources::kBetaApplicationIndex,  // App icon resource index.
        .app_icon_resource_id = IDR_X005_BETA,      // App icon resource id.
        .sandbox_sid_prefix =
            L"S-1-15-2-1941127513-2374863891-1051178141-157820919-3877654552-"
            L"934012150-",  // App container sid prefix for sandbox.
    },
    // A secondary install mode for Brave Dev
    {
        .size = sizeof(InstallConstants),
        .index = DEV_INDEX,  // The mode for the side-by-side dev channel.
        .install_switch = "chrome-dev",  // Install switch.
        .install_suffix = L"-Dev",       // Install suffix.
        .logo_suffix = L"Dev",           // Logo suffix.
        .app_guid =
            L"{BE3CBBFF-2856-4613-930F-C48FECA956DF}",  // A distinct app GUID.
        .base_app_name = L"Raven Dev",            // A distinct base_app_name.
        .base_app_id = L"RavenDev",               // A distinct base_app_id.
        .browser_prog_id_prefix = L"RavenDHTML",  // Browser ProgID prefix.
        .browser_prog_id_description =
            L"Raven Dev HTML Document",  // Browser ProgID description.
        .direct_launch_url_scheme = "raven-browser-dev",
        .pdf_prog_id_prefix = L"RavenDPDF",  // PDF ProgID prefix.
        .pdf_prog_id_description =
            L"Raven Dev PDF Document",  // PDF ProgID description.
        .active_setup_guid =
            L"{BE3CBBFF-2856-4613-930F-C48FECA956DF}",  // Active Setup GUID.
        .toast_activator_clsid = {0x552D9716,0xE138,0x4FC5,{0x91,0xA3,0xEA,0xCE,0xF6,0x5F,0x8D,0xF7}},  // Toast activator CLSID.
        .elevator_clsid = {0x3B8B0D91,0xBB46,0x42C7,{0x9A,0x7A,0xB1,0xA3,0xE6,0x9B,0x65,0x69}},  // Elevator CLSID.
        .elevator_iid = {0x1E43C77B,0x431E,0x4F13,{0x8E,0x7A,0x0C,0xCA,0x3D,0x6B,0x52,0x6B}},
        .default_channel_name = L"dev",  // Forced channel name.
        .channel_strategy = ChannelStrategy::FIXED,
        .supports_system_level = true,  // Supports system-level installs.
        .supports_set_as_default_browser =
            true,  // Supports in-product set as default browser UX.
        .app_icon_resource_index =
            icon_resources::kDevApplicationIndex,  // App icon resource index.
        .app_icon_resource_id = IDR_X004_DEV,      // App icon resource id.
        .sandbox_sid_prefix =
            L"S-1-15-2-1941127513-2374863891-1051178141-157820919-3877654552-"
            L"934012151-",  // App container sid prefix for sandbox.
    },
    // A secondary install mode for Brave SxS (canary).
    {
        .size = sizeof(InstallConstants),
        .index =
            NIGHTLY_INDEX,  // The mode for the side-by-side nightly channel.
        .install_switch = "chrome-sxs",  // Install switch.
        .install_suffix = L"-Nightly",   // Install suffix.
        .logo_suffix = L"Canary",        // Logo suffix.
        .app_guid =
            L"{5234F532-5D32-4D48-B452-CEA56D03762D}",  // A distinct app GUID.
        .base_app_name = L"Raven Nightly",        // A distinct base_app_name.
        .base_app_id = L"RavenNightly",           // A distinct base_app_id.
        .browser_prog_id_prefix = L"RavenSSHTM",  // Browser ProgID prefix.
        .browser_prog_id_description =
            L"Raven Nightly HTML Document",  // Browser ProgID description.
        .direct_launch_url_scheme = "raven-browser-nightly",
        .pdf_prog_id_prefix = L"RavenSSPDF",  // PDF ProgID prefix.
        .pdf_prog_id_description =
            L"Raven Nightly PDF Document",  // PDF ProgID description.
        .active_setup_guid =
            L"{5234F532-5D32-4D48-B452-CEA56D03762D}",  // Active Setup GUID.
        .toast_activator_clsid = {0xAFC5649A,0x5BDE,0x4530,{0xBA,0xAA,0x65,0xDE,0xC5,0xAF,0x2C,0x56}},  // Toast activator CLSID.
        .elevator_clsid = {0xA23A62CA,0xFA80,0x4D01,{0xA4,0x30,0x23,0xCA,0x5B,0x26,0x42,0x58}},  // Elevator CLSID.
        .elevator_iid = {0x1DB2116F,0xB060,0x4B27,{0x81,0xFE,0xE2,0xE4,0x66,0xEB,0x00,0xA4}},
        .default_channel_name = L"nightly",  // Forced channel name.
        .channel_strategy = ChannelStrategy::FIXED,
        .supports_system_level = true,  // Support system-level installs.
        .supports_set_as_default_browser =
            true,  // Support in-product set as default browser UX.
        .app_icon_resource_index =
            icon_resources::kSxSApplicationIndex,  // App icon resource index.
        .app_icon_resource_id = IDR_SXS,           // App icon resource id.
        .sandbox_sid_prefix =
            L"S-1-15-2-1941127513-2374863891-1051178141-157820919-3877654552-"
            L"934012152-",  // App container sid prefix for sandbox.
    },
});
#endif  // BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)
#else

// CHROMIUM_SRC_NOLINT
#define CHROMIUM_INDEX DEVELOPER_INDEX

inline constexpr auto kInstallModes = std::to_array<InstallConstants>({
    // The primary (and only) install mode for Brave developer build.
    {
        .size = sizeof(InstallConstants),
        .index = DEVELOPER_INDEX,  // The one and only mode for developer mode.
        .install_switch =
            "",  // No install switch for the primary install mode.
        .install_suffix =
            L"",  // Empty install_suffix for the primary install mode.
        .logo_suffix = L"",  // No logo suffix for the primary install mode.
        .app_guid =
            L"",  // Empty app_guid since no integraion with Brave Update.
        .base_app_name = L"Raven",     // A distinct base_app_name.
        .base_app_id = L"Raven",        // A distinct base_app_id.
        .browser_prog_id_prefix = L"RavenHTML",  // Browser ProgID prefix.
        .browser_prog_id_description =
            L"Raven HTML Document",  // Browser ProgID description.
        .direct_launch_url_scheme = "raven-browser",
        .pdf_prog_id_prefix = L"RavenPDF",  // PDF ProgID prefix.
        .pdf_prog_id_description =
            L"Raven PDF Document",  // PDF ProgID description.
        .active_setup_guid =
            L"{3A67CEDB-2687-4F17-A023-3681AF935241}",  // Active Setup GUID.
        .toast_activator_clsid = {0xC4846BE0,0x0FF9,0x496F,{0xB2,0x05,0xBB,0xF8,0x05,0x3D,0x54,0x46}},  // Toast activator CLSID.
        .elevator_clsid = {0x0497761A,0x2C5F,0x4832,{0xAB,0xDD,0xAA,0x99,0xBC,0x61,0x48,0x9C}},  // Elevator CLSID.
        .elevator_iid = {0x17239BF1,0x2D81,0x4871,{0xA8,0x7F,0xC7,0x2C,0xAC,0xBB,0xB5,0xA9}},
        .default_channel_name =
            L"",  // Empty default channel name since no update integration.
        .channel_strategy = ChannelStrategy::UNSUPPORTED,
        .supports_system_level = true,  // Supports system-level installs.
        .supports_set_as_default_browser =
            true,  // Supports in-product set as default browser UX.
        .app_icon_resource_index =
            icon_resources::kApplicationIndex,  // App icon resource index.
        .app_icon_resource_id = IDR_MAINFRAME,  // App icon resource id.
        .sandbox_sid_prefix =
            L"S-1-15-2-1941127513-2374863891-1051178141-157820919-3877654552-"
            L"934012148-",  // App container sid prefix for sandbox.
    },
});
#endif

}  // namespace install_static

#endif  // BRAVE_CHROMIUM_SRC_CHROME_INSTALL_STATIC_CHROMIUM_INSTALL_MODES_H_

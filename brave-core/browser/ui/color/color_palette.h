/* Copyright (c) 2022 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_COLOR_COLOR_PALETTE_H_
#define BRAVE_BROWSER_UI_COLOR_COLOR_PALETTE_H_

#include "third_party/skia/include/core/SkColor.h"

// Although most of colors are only used at brave_color_mixer.cc,
// test also needs some colors. So, defined all here.
inline constexpr SkColor kPrivateColorForTest = SkColorSetRGB(0xFF, 0x00, 0x00);
inline constexpr SkColor kLightColorForTest = SkColorSetRGB(0xFF, 0xFF, 0xFF);
inline constexpr SkColor kDarkColorForTest = SkColorSetRGB(0x11, 0x11, 0x11);
inline constexpr SkColor kDarkerColorForTest = SkColorSetRGB(0x00, 0x00, 0x00);

inline constexpr SkColor kPrivateFrame = SkColorSetRGB(0x1C, 0x16, 0x30);

inline constexpr SkColor kPrivateTorFrame = SkColorSetRGB(0x27, 0x16, 0x30);

inline constexpr SkColor kBraveNewTabBackgroundDark =
    SkColorSetRGB(0x10, 0x11, 0x1B);
inline constexpr SkColor kBraveNewTabBackgroundLight =
    SkColorSetRGB(0xE7, 0xE6, 0xEF);

inline constexpr SkAlpha kBraveDisabledControlAlpha = 0x66;  // 40%

#endif  // BRAVE_BROWSER_UI_COLOR_COLOR_PALETTE_H_

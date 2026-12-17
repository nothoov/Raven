/* Copyright (c) 2023 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/tabs/brave_tab_color_mixer.h"

#include <utility>

#include "base/containers/fixed_flat_map.h"
#include "base/feature_list.h"
#include "base/functional/bind.h"
#include "base/functional/callback_forward.h"
#include "base/logging.h"
#include "brave/browser/ui/color/brave_color_id.h"
#include "brave/ui/color/brave_ref_color_mixer.h"
#include "brave/ui/color/nala/nala_color_id.h"
#include "chrome/browser/themes/theme_properties.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "ui/color/color_id.h"
#include "ui/color/color_mixer.h"
#include "ui/color/color_provider.h"
#include "ui/color/color_provider_key.h"
#include "ui/color/color_recipe.h"
#include "ui/color/color_transform.h"
#include "ui/gfx/color_utils.h"

#if defined(TOOLKIT_VIEWS)
#include "brave/browser/ui/darker_theme/darker_theme_color_transform_factory.h"
#include "brave/browser/ui/darker_theme/features.h"
#endif  // defined(TOOLKIT_VIEWS)

namespace tabs {

namespace {

// Copied into the standard tab mixer after the toolbar and omnibox mixers.
// Leave extension themes, PWAs, private windows, forced colors and security
// colors alone. The optional OLED palette takes precedence over accent tint.
void ApplyRavenPalette(ui::ColorMixer& mixer, const ui::ColorProviderKey& key) {
  using Key = ui::ColorProviderKey;
  if (key.custom_theme || key.app_controller ||
      key.contrast_mode != Key::ContrastMode::kNormal ||
      key.forced_colors != Key::ForcedColors::kNone) {
    return;
  }
  const bool dark = key.color_mode == Key::ColorMode::kDark;
#if defined(TOOLKIT_VIEWS)
  const bool oled = dark && key.scheme_variant == Key::SchemeVariant::kDarker;
#else
  constexpr bool oled = false;
#endif
  if (!oled && ShouldUseAccentTintedPalette(key)) {
    return;
  }
  const SkColor frame = oled ? SK_ColorBLACK : dark ? 0xff10111b : 0xffe7e6ef;
  const SkColor bar = oled ? SK_ColorBLACK : dark ? 0xff1c1d2d : 0xfffbfaff;
  const SkColor field = oled ? SK_ColorBLACK : dark ? 0xff0e0e18 : 0xffefedf7;
  const SkColor panel = oled ? SK_ColorBLACK : dark ? 0xff141421 : 0xfffcfbff;
  const SkColor divider = oled ? 0xff34343b : dark ? 0xff393946 : 0xffd7d4e5;
  const SkColor hover = oled ? 0xff18181e : dark ? 0xff30303d : 0xffefedf8;
  const SkColor selected = oled ? 0xff29243a : dark ? 0xff3b354e : 0xffe6dfff;
  const SkColor text = dark ? 0xfffaf9ff : 0xff22222d;
  const SkColor icon = dark ? 0xffe4e4f0 : 0xff393845;
  const SkColor muted = dark ? 0xffacacbc : 0xff626174;
  const SkColor accent = dark ? 0xffc1afff : 0xff6649be;
  const SkColor active_tab = oled ? 0xff1e1c29 : dark ? 0xff292a40 : 0xfffefcff;
  const SkColor active_text = dark ? 0xffeeeeff : 0xff282044;
  const SkColor resting_tab = oled ? SK_ColorBLACK : dark ? 0xff1c1d23 : 0xfff8f6ff;
  const SkColor search_button = oled ? hover : dark ? 0xff343445 : 0xfffefcff;
  const SkColor rail = oled ? SK_ColorBLACK : dark ? 0xff181521 : 0xfff2f0fa;
  const SkColor rail_hover = oled ? hover : dark ? 0xff31293f : 0xffe6dff6;
  const SkColor rail_selected = oled ? selected : dark ? 0xff473762 : 0xffd7c9f8;
  const SkColor rail_divider = oled ? divider : dark ? 0xff463a59 : 0xffcec4e6;

  // The same surfaces are used for native confirmations, toolbar bubbles,
  // lists and inputs. Keep warning, validation and disabled states distinct.
  const SkColor on_accent = dark ? 0xff18112c : 0xffffffff;
  const SkColor inset = oled ? 0xff101014 : dark ? 0xff232339 : 0xffefedf9;
  const SkColor focus = dark ? 0xff83eaf9 : 0xff006f82;
  mixer[ui::kColorDialogBackground] = {panel};
  mixer[ui::kColorDialogForeground] = {text};
  mixer[ui::kColorBubbleBackground] = {panel};
  mixer[ui::kColorBubbleBorder] = {divider};
  mixer[ui::kColorBubbleFooterBackground] = {bar};
  mixer[ui::kColorBubbleFooterBorder] = {divider};
  mixer[ui::kColorSubtleEmphasisBackground] = {inset};
  mixer[ui::kColorLabelForeground] = {text};
  mixer[ui::kColorLabelForegroundSecondary] = {muted};
  mixer[ui::kColorSeparator] = {divider};
  mixer[ui::kColorLinkForeground] = {accent};
  mixer[ui::kColorLinkForegroundOnBubbleFooter] = {accent};
  mixer[ui::kColorLinkForegroundPressed] = {focus};
  mixer[ui::kColorFocusableBorderFocused] = {focus};
  mixer[ui::kColorFocusableBorderUnfocused] = {divider};
  mixer[ui::kColorButtonBackgroundProminent] = {accent};
  mixer[ui::kColorButtonBackgroundProminentFocused] = {accent};
  mixer[ui::kColorButtonForegroundProminent] = {on_accent};
  mixer[ui::kColorButtonBackgroundTonal] = {selected};
  mixer[ui::kColorButtonBackgroundTonalFocused] = {selected};
  mixer[ui::kColorButtonForegroundTonal] = {active_text};
  mixer[ui::kColorButtonForeground] = {accent};
  mixer[ui::kColorButtonBorder] = {rail_divider};
  mixer[ui::kColorCheckboxContainer] = {accent};
  mixer[ui::kColorCheckboxCheck] = {on_accent};
  mixer[ui::kColorCheckboxOutline] = {muted};
  mixer[ui::kColorCheckboxForegroundChecked] = {accent};
  mixer[ui::kColorCheckboxForegroundUnchecked] = {muted};
  mixer[ui::kColorToggleButtonTrackOn] = {accent};
  mixer[ui::kColorToggleButtonThumbOn] = {on_accent};
  mixer[ui::kColorTextfieldBackground] = {field};
  mixer[ui::kColorTextfieldForeground] = {text};
  mixer[ui::kColorTextfieldForegroundPlaceholder] = {muted};
  mixer[ui::kColorTextfieldSelectionBackground] = {selected};
  mixer[ui::kColorTextfieldSelectionForeground] = {text};
  mixer[ui::kColorTextfieldOutline] = {rail_divider};
  mixer[ui::kColorComboboxBackground] = {inset};
  mixer[ui::kColorDropdownBackground] = {panel};
  mixer[ui::kColorDropdownForeground] = {text};
  mixer[ui::kColorDropdownBackgroundSelected] = {selected};
  mixer[ui::kColorDropdownForegroundSelected] = {text};
  mixer[ui::kColorTooltipBackground] = {bar};
  mixer[ui::kColorTooltipForeground] = {text};
  mixer[ui::kColorThrobber] = {accent};

  mixer[ui::kColorFrameActive] = {frame};
  mixer[ui::kColorFrameInactive] = {frame};
  if (oled) {
    mixer[kColorNewTabPageBackground] = {frame};
  }
  mixer[kColorToolbar] = {bar};
  mixer[kColorToolbarText] = {text};
  mixer[kColorToolbarButtonText] = {text};
  mixer[kColorToolbarButtonIcon] = {icon};
  mixer[kColorToolbarButtonIconHovered] = {text};
  mixer[kColorToolbarButtonIconPressed] = {accent};
  mixer[kColorToolbarButtonActivated] = {accent};
  mixer[kColorToolbarActionItemEngaged] = {accent};
  mixer[kColorToolbarButtonBorder] = {divider};
  mixer[kColorToolbarSeparator] = {divider};
  mixer[kColorToolbarContentAreaSeparator] = {divider};
  mixer[kColorToolbarTopSeparatorFrameActive] = {bar};
  mixer[kColorToolbarTopSeparatorFrameInactive] = {bar};
  mixer[kColorToolbarInkDropHover] = {
      SkColorSetA(text, dark ? 0x13 : 0x10)};
  mixer[kColorToolbarInkDropRipple] = {SkColorSetA(accent, 0x30)};
  mixer[kColorDownloadToolbarButtonActive] = {accent};
  mixer[kColorBraveDownloadToolbarButtonActive] = {accent};
  mixer[kColorBookmarkBarForeground] = {text};
  mixer[kColorBookmarkBarInstructionsLink] = {accent};
  mixer[kColorBraveContentsOutline] = {divider};
  mixer[kColorSidebarButtonBase] = {icon};
  mixer[kColorSidebarButtonPressed] = {accent};
  mixer[kColorSidebarSeparator] = {divider};
  mixer[kColorSidebarPanelHeaderTitle] = {text};
  mixer[kColorSidebarPanelHeaderButton] = {icon};
  mixer[kColorSidebarPanelHeaderButtonHovered] = {accent};
  mixer[kColorBraveSplitViewActiveWebViewBorder] = {accent};
  mixer[kColorBraveSplitViewInactiveWebViewBorder] = {divider};
  mixer[kColorBraveSplitViewTileDivider] = {divider};

  mixer[kColorTabBackgroundActiveFrameActive] = {active_tab};
  mixer[kColorTabBackgroundActiveFrameInactive] = {active_tab};
  mixer[kColorTabBackgroundInactiveFrameActive] = {resting_tab};
  mixer[kColorTabBackgroundInactiveFrameInactive] = {resting_tab};
  mixer[kColorTabBackgroundInactiveHoverFrameActive] = {hover};
  mixer[kColorTabBackgroundInactiveHoverFrameInactive] = {hover};
  mixer[kColorTabBackgroundSelectedFrameActive] = {selected};
  mixer[kColorTabBackgroundSelectedFrameInactive] = {selected};
  mixer[kColorTabForegroundActiveFrameActive] = {active_text};
  mixer[kColorTabForegroundActiveFrameInactive] = {active_text};
  // Inactive text already gets a 70% opacity transform in this mixer.
  mixer[kColorTabForegroundInactiveFrameActive] = {text};
  mixer[kColorTabForegroundInactiveFrameInactive] = {icon};
  mixer[kColorTabForegroundInactiveHoverFrameActive] = {text};
  mixer[kColorTabForegroundInactiveHoverFrameInactive] = {text};
  mixer[kColorTabDividerFrameActive] = {divider};
  mixer[kColorTabDividerFrameInactive] = {divider};
  mixer[kColorTabStrokeFrameActive] = {divider};
  mixer[kColorTabStrokeFrameInactive] = {divider};
  mixer[kColorTabFocusRingActive] = {accent};
  mixer[kColorTabFocusRingInactive] = {accent};
  mixer[kColorTabThrobber] = {accent};
  mixer[kColorTabThrobberPreconnect] = {muted};
  mixer[kColorNewTabButtonCRForegroundFrameActive] = {icon};
  mixer[kColorNewTabButtonCRBackgroundFrameActive] = {search_button};
  mixer[kColorNewTabButtonCRBackgroundFrameInactive] = {search_button};
  mixer[kColorTabSearchButtonCRForegroundFrameActive] = {icon};
  mixer[kColorBraveVerticalTabInactiveBackground] = {rail};
  mixer[kColorBraveVerticalTabActiveBackground] = {rail_selected};
  mixer[kColorBraveVerticalTabHoveredBackground] = {rail_hover};
  mixer[kColorBraveVerticalTabSeparator] = {rail_divider};
  mixer[kColorBraveVerticalTabNTBIconColor] = {accent};
  mixer[kColorBraveVerticalTabNTBTextColor] = {text};
  mixer[kColorBraveVerticalTabNTBShortcutTextColor] = {muted};

  mixer[kColorLocationBarBackground] = {field};
  mixer[kColorLocationBarBackgroundHovered] = {rail};
  mixer[kColorLocationBarBorder] = {oled ? divider : field};
  mixer[kColorLocationBarFocusRing] = {accent};
  mixer[kColorLocationBarHoveredShadow] = {SkColorSetA(accent, 0x26)};
  mixer[kColorOmniboxText] = {text};
  mixer[kColorOmniboxTextDimmed] = {muted};
  mixer[kColorOmniboxResultsBackground] = {panel};
  mixer[kColorOmniboxResultsBackgroundHovered] = {hover};
  mixer[kColorOmniboxResultsBackgroundSelected] = {selected};
  mixer[kColorOmniboxResultsTextDimmed] = {muted};
  mixer[kColorOmniboxResultsTextSelected] = {text};
  mixer[kColorOmniboxResultsIcon] = {icon};
  mixer[kColorOmniboxResultsIconSelected] = {accent};
  mixer[kColorOmniboxResultsUrl] = {accent};
  mixer[kColorOmniboxResultsUrlSelected] = {accent};
  mixer[kColorOmniboxResultsFocusIndicator] = {accent};
  mixer[kColorBraveOmniboxResultViewSeparator] = {divider};

  mixer[ui::kColorMenuBackground] = {panel};
  mixer[ui::kColorAppMenuProfileRowBackground] = {rail_hover};
  mixer[ui::kColorAppMenuRowBackgroundHovered] = {rail_selected};
  mixer[ui::kColorMenuBorder] = {divider};
  mixer[ui::kColorMenuIcon] = {icon};
  mixer[ui::kColorMenuItemBackgroundSelected] = {selected};
  mixer[ui::kColorMenuItemForeground] = {text};
  mixer[ui::kColorMenuItemForegroundSelected] = {text};
  mixer[ui::kColorMenuItemForegroundSecondary] = {muted};
  mixer[ui::kColorMenuSeparator] = {divider};
}

// An achromatic user color carries no hue - SkColorToHSL() reports 0 for it,
// which HSLShift() would then apply as red. Its generated palette is already
// neutral, so use the palette colors without any tinting.
bool ShouldTintWithUserColor(const ui::ColorProviderKey& key) {
  if (!ShouldUseAccentTintedPalette(key)) {
    return false;
  }

  if (!key.user_color.has_value()) {
    return false;
  }

  const SkColor user_color = *key.user_color;
  return SkColorGetR(user_color) != SkColorGetG(user_color) ||
         SkColorGetG(user_color) != SkColorGetB(user_color);
}

SkColor GetActiveVerticalTabBackgroundColor(const ui::ColorProviderKey& key,
                                            SkColor input,
                                            const ui::ColorMixer& mixer) {
  const auto default_color =
      mixer.GetResultColor(nala::kColorDesktopbrowserTabbarActiveTabVertical);
  if (!ShouldTintWithUserColor(key)) {
    return default_color;
  }

  // Extract Hue of tab foreground color and apply Saturation and Lightness for
  // vertical tabs.
  color_utils::HSL hsl;
  color_utils::SkColorToHSL(*key.user_color, &hsl);

  hsl.s = 0.6;    // A little more saturation as default color is grayish.
  hsl.l = 0.485;  // A little bit darker

  return color_utils::HSLShift(default_color, hsl);
}

SkColor GetHoveredTabBackgroundColor(const ui::ColorProviderKey& key,
                                     nala::Color default_color_id,
                                     SkColor input,
                                     const ui::ColorMixer& mixer) {
  CHECK(default_color_id == nala::kColorDesktopbrowserTabbarHoverTabVertical ||
        default_color_id == nala::kColorDesktopbrowserTabbarHoverTabHorizontal);

  const auto default_color = mixer.GetResultColor(default_color_id);
  if (!ShouldTintWithUserColor(key)) {
    // Defaults to Nala if no user color.
    return default_color;
  }

  CHECK_EQ(std::to_underlying(ui::ColorProviderKey::ColorMode::kLight), 0);
  CHECK_EQ(std::to_underlying(ui::ColorProviderKey::ColorMode::kDark), 1);

  constexpr auto kHSLShiftMap =
      base::MakeFixedFlatMap<nala::Color, std::array<color_utils::HSL, 2>>({
          {nala::kColorDesktopbrowserTabbarHoverTabVertical,
           {color_utils::HSL{
                .h = -1, .s = 0.5, .l = 0.8},  // Light mode : lighter
            color_utils::HSL{
                .h = -1, .s = 0.6, .l = 0.5}}},  // Dark mode : More saturation
          {nala::kColorDesktopbrowserTabbarHoverTabHorizontal,
           {color_utils::HSL{
                .h = -1,
                .s = 0.9,
                .l = 0.8},  // Light-mode: More saturation and lighter
            color_utils::HSL{
                .h = -1,
                .s = 0.55,
                .l = 0.52}}},  // Dark-mode: A little more saturation
                               // and a little bit darker
      });

  const color_utils::HSL& shift =
      kHSLShiftMap.at(default_color_id).at(std::to_underlying(key.color_mode));
  return color_utils::HSLShift(default_color, shift);
}

SkColor GetSplitViewTileBackgroundColor(const ui::ColorProviderKey& key,
                                        nala::Color default_color_id,
                                        SkColor input,
                                        const ui::ColorMixer& mixer) {
  const auto default_color = mixer.GetResultColor(default_color_id);
  if (!ShouldTintWithUserColor(key)) {
    return default_color;
  }

  CHECK_EQ(std::to_underlying(ui::ColorProviderKey::ColorMode::kLight), 0);
  CHECK_EQ(std::to_underlying(ui::ColorProviderKey::ColorMode::kDark), 1);

  // Derive split view tile backgrounds similarly to hovered tab backgrounds,
  // keeping the original hue while adjusting saturation and lightness
  // depending on the color mode and orientation.
  constexpr auto kHSLShiftMap =
      base::MakeFixedFlatMap<nala::Color, std::array<color_utils::HSL, 2>>({
          {nala::kColorDesktopbrowserTabbarSplitViewBackgroundHorizontal,
           {color_utils::HSL{.h = -1, .s = 0.65, .l = 0.59},   // Light mode
            color_utils::HSL{.h = -1, .s = 0.55, .l = 0.4}}},  // Dark mode
          {nala::kColorDesktopbrowserTabbarSplitViewBackgroundVertical,
           {color_utils::HSL{.h = -1, .s = 0.5, .l = 0.52},    // Light mode
            color_utils::HSL{.h = -1, .s = 0.6, .l = 0.52}}},  // Dark mode
      });

  const color_utils::HSL& shift =
      kHSLShiftMap.at(default_color_id).at(std::to_underlying(key.color_mode));
  return color_utils::HSLShift(default_color, shift);
}

}  // namespace

void AddBraveTabThemeColorMixer(ui::ColorProvider* provider,
                                const ui::ColorProviderKey& key) {
  auto& mixer = provider->AddMixer();

  if (key.custom_theme) {
    mixer[kColorBraveSplitViewTileBackgroundHorizontal] = {
        SkColorSetARGB(0x1A, 0x00, 0x00, 0x00)};
    mixer[kColorBraveSplitViewTileBackgroundVertical] = {
        kColorBraveSplitViewTileBackgroundHorizontal};
    mixer[kColorBraveSplitViewTileBackgroundBorder] = {
        SkColorSetARGB(0x34, 0xFF, 0xFF, 0xFF)};
    mixer[kColorBraveSplitViewTileDivider] = {kColorTabDividerFrameActive};
    mixer[kColorBraveVerticalTabActiveBackground] = {
        kColorTabBackgroundInactiveFrameActive};
    mixer[kColorBraveVerticalTabHoveredBackground] = {
        ui::AlphaBlend(kColorBraveVerticalTabActiveBackground,
                       kColorBraveVerticalTabInactiveBackground,
                       /* 40% opacity */ 0.4 * SK_AlphaOPAQUE)};
  } else {
    mixer[kColorBraveSplitViewTileBackgroundHorizontal] = {base::BindRepeating(
        &GetSplitViewTileBackgroundColor, key,
        nala::kColorDesktopbrowserTabbarSplitViewBackgroundHorizontal)};
    mixer[kColorBraveSplitViewTileBackgroundVertical] = {base::BindRepeating(
        &GetSplitViewTileBackgroundColor, key,
        nala::kColorDesktopbrowserTabbarSplitViewBackgroundVertical)};
    mixer[kColorBraveSplitViewTileBackgroundBorder] = {SK_ColorTRANSPARENT};
    mixer[kColorBraveSplitViewTileDivider] = {
        nala::kColorDesktopbrowserTabbarSplitViewDivider};
    mixer[kColorBraveVerticalTabActiveBackground] = {
        base::BindRepeating(&GetActiveVerticalTabBackgroundColor, key)};
    mixer[kColorTabBackgroundInactiveHoverFrameActive] = {base::BindRepeating(
        &GetHoveredTabBackgroundColor, key,
        nala::kColorDesktopbrowserTabbarHoverTabHorizontal)};
    mixer[kColorBraveVerticalTabHoveredBackground] = {
        base::BindRepeating(&GetHoveredTabBackgroundColor, key,
                            nala::kColorDesktopbrowserTabbarHoverTabVertical)};
  }

  mixer[kColorBraveVerticalTabInactiveBackground] = {kColorToolbar};
  mixer[kColorBraveVerticalTabSeparator] = {
      nala::kColorDesktopbrowserToolbarButtonOutline};
  mixer[kColorBraveVerticalTabNTBIconColor] = {
      kColorTabForegroundInactiveFrameActive};
  mixer[kColorBraveVerticalTabNTBTextColor] = {
      kColorTabForegroundInactiveFrameActive};
  mixer[kColorBraveVerticalTabNTBShortcutTextColor] = {
      kColorTabForegroundActiveFrameActive};
  mixer[kColorBraveSplitViewMenuItemIcon] = {nala::kColorIconDefault};
  mixer[kColorBraveSplitViewUrl] = {nala::kColorTextTertiary};
  mixer[kColorBraveSplitViewMenuButtonBorder] = {nala::kColorDividerSubtle};
  mixer[kColorBraveSplitViewActiveWebViewBorder] = {nala::kColorPrimary50};
  mixer[kColorBraveSplitViewMenuButtonBackground] = {
      nala::kColorContainerBackground};
  mixer[kColorBraveSplitViewMenuButtonIcon] = {nala::kColorIconInteractive};

  mixer[kColorBraveSharedPinnedTabDummyViewThumbnailBorder] = {
      nala::kColorDividerSubtle};
  mixer[kColorBraveSharedPinnedTabDummyViewDescription] = {
      nala::kColorTextSecondary};
  mixer[kColorBraveSharedPinnedTabDummyViewTitle] = {nala::kColorTextPrimary};
  mixer[kColorBraveSharedPinnedTabDummyViewBackground] = {
      nala::kColorContainerBackground};
  mixer[kColorBraveSplitViewInactiveWebViewBorder] = {
      nala::kColorDesktopbrowserToolbarButtonOutline};

  ApplyRavenPalette(mixer, key);

  auto& postprocessing_mixer = provider->AddPostprocessingMixer();
  auto apply_opacity_for_inactive_tab_foreground =
      base::BindRepeating([](SkColor input, const ui::ColorMixer& mixer) {
        return SkColorSetA(input,
                           0xFF * 0.7);  // 70% opacity of the input
      });

  // Note that this opacity adjustment will be overriden when darker theme
  // is applied.
  postprocessing_mixer[kColorTabForegroundInactiveFrameActive] =
      ui::ColorTransform(apply_opacity_for_inactive_tab_foreground);
  postprocessing_mixer[kColorTabForegroundInactiveFrameInactive] =
      ui::ColorTransform(apply_opacity_for_inactive_tab_foreground);
  // Upstream's hover IDs reference the ones above, but references skip
  // postprocessing mixers, so repeat the adjustment.
  postprocessing_mixer[kColorTabForegroundInactiveHoverFrameActive] =
      ui::ColorTransform(apply_opacity_for_inactive_tab_foreground);
  postprocessing_mixer[kColorTabForegroundInactiveHoverFrameInactive] =
      ui::ColorTransform(apply_opacity_for_inactive_tab_foreground);

#if defined(TOOLKIT_VIEWS)
  if (!base::FeatureList::IsEnabled(
          darker_theme::features::kBraveDarkerTheme) ||
      key.custom_theme ||
      key.scheme_variant != ui::ColorProviderKey::SchemeVariant::kDarker) {
    return;
  }

  // Tab background
  // : active/inactive tab X active/inactive frame
  postprocessing_mixer[kColorTabBackgroundActiveFrameActive] =
      darker_theme::ApplyDarknessFromColor(nala::kColorPrimitiveNeutral20);
  postprocessing_mixer[kColorTabBackgroundActiveFrameInactive] =
      darker_theme::ApplyDarknessFromColor(nala::kColorPrimitiveNeutral20);
  postprocessing_mixer[kColorTabBackgroundInactiveFrameActive] = {
      ui::kColorFrameActive};
  postprocessing_mixer[kColorTabBackgroundInactiveFrameInactive] = {
      ui::kColorFrameInactive};

  // Tab foreground - such as title text
  // : active/inactive tab X active/inactive frame
  postprocessing_mixer[kColorTabForegroundActiveFrameActive] =
      darker_theme::ApplyDarknessFromColor(nala::kColorPrimitiveNeutral90);
  postprocessing_mixer[kColorTabForegroundActiveFrameInactive] = {
      kColorTabForegroundActiveFrameActive};
  postprocessing_mixer[kColorTabForegroundInactiveFrameActive] =
      darker_theme::ApplyDarknessFromColor(nala::kColorPrimitiveNeutral60);
  postprocessing_mixer[kColorTabForegroundInactiveFrameInactive] =
      darker_theme::ApplyDarknessFromColor(nala::kColorPrimitiveNeutral60);
  postprocessing_mixer[kColorTabForegroundInactiveHoverFrameActive] =
      darker_theme::ApplyDarknessFromColor(nala::kColorPrimitiveNeutral60);
  postprocessing_mixer[kColorTabForegroundInactiveHoverFrameInactive] =
      darker_theme::ApplyDarknessFromColor(nala::kColorPrimitiveNeutral60);

  // Tab hovered background
  postprocessing_mixer[kColorTabBackgroundInactiveHoverFrameActive] =
      darker_theme::ApplyDarknessFromColor(nala::kColorPrimitiveNeutral10);

  // Split view tile background - horizontal/vertical
  postprocessing_mixer[kColorBraveSplitViewTileBackgroundHorizontal] =
      darker_theme::ApplyDarknessFromColor(nala::kColorPrimitiveNeutral5);
  postprocessing_mixer[kColorBraveSplitViewTileBackgroundVertical] =
      darker_theme::ApplyDarknessFromColor(nala::kColorPrimitiveNeutral0);

  // NewTabButton
  postprocessing_mixer[kColorNewTabButtonForegroundFrameActive] = {
      kColorTabForegroundActiveFrameActive};
  postprocessing_mixer[kColorNewTabButtonForegroundFrameInactive] = {
      kColorTabForegroundActiveFrameInactive};
  postprocessing_mixer[kColorNewTabButtonBackgroundFrameActive] = {
      ui::kColorFrameActive};
  postprocessing_mixer[kColorNewTabButtonBackgroundFrameInactive] = {
      ui::kColorFrameInactive};

  // Tab-strip control / combo-button icons (tab search, horizontal +,
  // workspaces, scroll chevrons, vertical-tab toolbar search). Chromium maps
  // these CR color IDs through regular-mixer ColorId references, which cannot
  // see this postprocessing mixer's overrides of tab-foreground colors — so
  // without an explicit recipe here the icons keep the regular dark-theme
  // (near-white) color. Match toolbar icons instead.
  const SkColor toolbar_icon =
      postprocessing_mixer.GetResultColor(kColorToolbarButtonIcon);
  const SkColor toolbar_icon_inactive =
      postprocessing_mixer.GetResultColor(kColorToolbarButtonIconInactive);
  postprocessing_mixer[kColorNewTabButtonCRForegroundFrameActive] = {
      toolbar_icon};
  postprocessing_mixer[kColorNewTabButtonCRForegroundFrameInactive] = {
      toolbar_icon_inactive};
  postprocessing_mixer[kColorTabSearchButtonCRForegroundFrameActive] = {
      toolbar_icon};
  postprocessing_mixer[kColorTabSearchButtonCRForegroundFrameInactive] = {
      toolbar_icon_inactive};

  // Vertical tabs
  postprocessing_mixer[kColorBraveVerticalTabActiveBackground] =
      darker_theme::ApplyDarknessFromColor(nala::kColorPrimitiveNeutral20);
  postprocessing_mixer[kColorBraveVerticalTabHoveredBackground] =
      darker_theme::ApplyDarknessFromColor(nala::kColorPrimitiveNeutral10);
  postprocessing_mixer[kColorBraveVerticalTabInactiveBackground] = {
      kColorToolbar};
  postprocessing_mixer[kColorBraveVerticalTabSeparator] = {
      nala::kColorPrimitiveNeutral15};

  postprocessing_mixer[kColorBraveVerticalTabNTBIconColor] = {toolbar_icon};
  postprocessing_mixer[kColorBraveVerticalTabNTBTextColor] = {toolbar_icon};
  postprocessing_mixer[kColorBraveVerticalTabNTBShortcutTextColor] = {
      toolbar_icon};
  ApplyRavenPalette(postprocessing_mixer, key);
#endif  // defined(TOOLKIT_VIEWS)
}

void AddBraveTabPrivateThemeColorMixer(ui::ColorProvider* provider,
                                       const ui::ColorProviderKey& key) {
  auto& mixer = provider->AddMixer();
  mixer[kColorBraveVerticalTabActiveBackground] = {
      nala::kColorPrimitivePrivateWindow30};
  mixer[kColorBraveVerticalTabInactiveBackground] = {
      mixer.GetResultColor(kColorToolbar)};
  mixer[kColorBraveVerticalTabHoveredBackground] = {
      nala::kColorPrimitivePrivateWindow15};
  mixer[kColorBraveSplitViewTileBackgroundHorizontal] = {
      nala::kColorPrimitivePrivateWindow10};
  mixer[kColorBraveSplitViewTileBackgroundVertical] = {
      nala::kColorPrimitivePrivateWindow5};
  mixer[kColorBraveSplitViewTileDivider] = {
      nala::kColorPrimitivePrivateWindow20};
  mixer[kColorBraveSplitViewTileBackgroundBorder] = {SK_ColorTRANSPARENT};
}

void AddBraveTabTorThemeColorMixer(ui::ColorProvider* provider,
                                   const ui::ColorProviderKey& key) {
  auto& mixer = provider->AddMixer();
  mixer[kColorBraveVerticalTabActiveBackground] = {
      nala::kColorPrimitiveTorWindow30};
  mixer[kColorBraveVerticalTabInactiveBackground] = {
      mixer.GetResultColor(kColorToolbar)};
  mixer[kColorBraveVerticalTabHoveredBackground] = {
      nala::kColorPrimitiveTorWindow15};
  mixer[kColorBraveSplitViewTileBackgroundHorizontal] = {
      nala::kColorPrimitiveTorWindow10};
  mixer[kColorBraveSplitViewTileBackgroundVertical] = {
      nala::kColorPrimitiveTorWindow5};
  mixer[kColorBraveSplitViewTileDivider] = {nala::kColorPrimitiveTorWindow20};
  mixer[kColorBraveSplitViewTileBackgroundBorder] = {SK_ColorTRANSPARENT};
}

}  // namespace tabs

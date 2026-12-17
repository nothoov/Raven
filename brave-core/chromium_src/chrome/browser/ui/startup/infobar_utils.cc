/* Copyright (c) 2021 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/startup/brave_obsolete_system_infobar_delegate.h"
#include "build/build_config.h"
#include "chrome/browser/ui/session_crashed_bubble.h"
#include "chrome/browser/ui/startup/google_api_keys_infobar_delegate.h"
#include "components/infobars/content/content_infobar_manager.h"

#if BUILDFLAG(IS_WIN) || BUILDFLAG(IS_MAC)
#include "chrome/browser/ui/startup/obsolete_system_infobar_delegate.h"
#endif

class BraveGoogleKeysInfoBarDelegate {
 public:
  static void Create(infobars::ContentInfoBarManager* infobar_manager) {
    // lulz
  }
};

#define GoogleApiKeysInfoBarDelegate BraveGoogleKeysInfoBarDelegate

#if BUILDFLAG(IS_WIN) || BUILDFLAG(IS_MAC)
#define ObsoleteSystemInfoBarDelegate BraveObsoleteSystemInfoBarDelegate
#endif

#if BUILDFLAG(IS_WIN)
#include "chrome/browser/ui/startup/infobar_utils.h"
#define AddInfoBarsIfNecessary AddInfoBarsWithoutPrimaryPrompt
#endif
#include <chrome/browser/ui/startup/infobar_utils.cc>
#if BUILDFLAG(IS_WIN)
#undef AddInfoBarsIfNecessary
#endif

#if BUILDFLAG(IS_WIN) || BUILDFLAG(IS_MAC)
#undef ObsoleteSystemInfoBarDelegate
#endif

#undef GoogleApiKeysInfoBarDelegate

#if BUILDFLAG(IS_WIN)
#include "base/functional/callback_helpers.h"
#include "base/task/sequenced_task_runner.h"
#include "base/time/time.h"
#include "brave/components/vector_icons/vector_icons.h"
#include "chrome/browser/default_browser/default_browser_manager.h"
#include "chrome/browser/lifetime/browser_shutdown.h"
#include "chrome/browser/shell_integration.h"
#include "chrome/browser/win/taskbar_manager.h"
#include "chrome/installer/util/install_util.h"
#include "chrome/installer/util/shell_util.h"
#include "components/constrained_window/constrained_window_views.h"
#include "components/version_info/version_info.h"
#include "ui/base/base_window.h"
#include "ui/base/models/image_model.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/color/color_id.h"
#include "ui/gfx/font_list.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/controls/button/checkbox.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/widget/widget.h"
#include "ui/views/window/dialog_delegate.h"

namespace {
using PrimaryWindow = base::WeakPtr<BrowserWindowInterface>;
constexpr char kPrimaryDismissed[] = "raven.primary_browser.dismissed";
constexpr char kPrimaryLastShown[] = "raven.primary_browser.last_shown";
constexpr auto kPrimaryPinChannel =
    browser_util::PinAppToTaskbarChannel::kDefaultBrowserModalDialogWithoutSettingsImage;

bool CanOfferPrimary(const PrimaryWindow& browser) {
  if (!browser || browser->IsDeleteScheduled() ||
      browser_shutdown::HasShutdownStarted() || browser_shutdown::IsTryingToQuit() ||
      browser->GetType() != BrowserWindowInterface::Type::TYPE_NORMAL ||
      !browser->GetProfile()->IsRegularProfile() ||
      browser->GetProfile()->IsOffTheRecord() ||
      browser->GetProfile()->IsGuestSession()) {
    return false;
  }
  auto* state = g_browser_process->local_state();
  auto* profile_prefs = browser->GetProfile()->GetPrefs();
  return state && !state->IsManagedPreference(prefs::kDefaultBrowserSettingEnabled) &&
         shell_integration::GetDefaultBrowserSetPermission() ==
             shell_integration::SET_DEFAULT_INTERACTIVE &&
         state->GetString(prefs::kBrowserSuppressDefaultBrowserPrompt) !=
             version_info::GetVersionNumber() &&
         !profile_prefs->IsManagedPreference(kPrimaryDismissed) &&
         !profile_prefs->GetBoolean(kPrimaryDismissed);
}

void ShowPrimaryPrompt(PrimaryWindow browser, bool can_pin) {
  if (!CanOfferPrimary(browser)) {
    return;
  }
  auto* window = browser->GetWindow();
  if (!window || !window->IsVisible() || window->IsMinimized() ||
      window->IsFullscreen() || !window->GetNativeWindow()) {
    return;
  }

  const bool german = g_browser_process->GetApplicationLocale().starts_with("de");
  const auto* title = german ? u"Raven als Standardbrowser?"
                             : u"Make Raven your primary browser?";
  auto dialog = std::make_unique<views::DialogDelegate>();
  dialog->SetAccessibleTitle(title);
  dialog->SetShowTitle(false);
  dialog->SetShowCloseButton(false);
  dialog->SetModalType(ui::mojom::ModalType::kWindow);
  dialog->set_use_round_corners(true);
  dialog->set_corner_radius(18);
  dialog->set_fixed_width(452);
  dialog->set_margins(gfx::Insets());
  dialog->SetDefaultButton(static_cast<int>(ui::mojom::DialogButton::kNone));
  dialog->SetButtonLabel(ui::mojom::DialogButton::kOk,
                         german ? u"Als Standardbrowser festlegen"
                                : u"Set as primary browser");
  dialog->SetButtonLabel(ui::mojom::DialogButton::kCancel,
                         german ? u"Jetzt nicht" : u"Not now");
  dialog->SetButtonStyle(ui::mojom::DialogButton::kOk, ui::ButtonStyle::kProminent);
  auto* body = dialog->SetContentsView(std::make_unique<views::View>());
  body->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kVertical, gfx::Insets(24), 18));
  auto* summary = body->AddChildView(std::make_unique<views::View>());
  auto* row = summary->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kHorizontal, gfx::Insets(), 14));
  row->set_cross_axis_alignment(views::BoxLayout::CrossAxisAlignment::kCenter);
  auto* mark = summary->AddChildView(std::make_unique<views::ImageView>(
      ui::ImageModel::FromVectorIcon(kAppMenuColorIcon, ui::kColorIcon, 34)));
  mark->SetBorder(views::CreateEmptyBorder(gfx::Insets(10)));
  mark->SetBackground(views::CreateRoundedRectBackground(0xff27243e, 15));
  auto* copy = summary->AddChildView(std::make_unique<views::View>());
  row->SetFlexForView(copy, 1);
  copy->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kVertical, gfx::Insets(), 6));
  auto* heading = copy->AddChildView(std::make_unique<views::Label>(title));
  heading->SetFontList(heading->font_list().DeriveWithSizeDelta(6)
                           .DeriveWithWeight(gfx::Font::Weight::SEMIBOLD));
  heading->SetMultiLine(true);
  heading->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  auto* message = copy->AddChildView(std::make_unique<views::Label>(
      german ? u"Wähle Raven in den Windows-Einstellungen, um Links aus "
               u"anderen Apps hier zu öffnen."
             : u"Choose Raven in Windows Settings to open links from "
               u"other apps here."));
  message->SetEnabledColor(ui::kColorLabelForegroundSecondary);
  message->SetMultiLine(true);
  message->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  auto* options = body->AddChildView(std::make_unique<views::View>());
  options->SetBackground(views::CreateRoundedRectBackground(
      ui::kColorSubtleEmphasisBackground, 12));
  options->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kVertical, gfx::Insets::VH(9, 12), 8));
  views::Checkbox* pin = nullptr;
  if (can_pin) {
    pin = options->AddChildView(std::make_unique<views::Checkbox>(
        german ? u"Raven an die Taskleiste anheften" : u"Pin Raven to the taskbar"));
  }
  auto* dismiss = options->AddChildView(std::make_unique<views::Checkbox>(
      german ? u"Diese Nachricht nicht mehr anzeigen"
             : u"Don't show this message again"));
  dismiss->SetMultiLine(true);

  // The callback and its controls have the same dialog lifetime. Never
  // retain a profile or window across the asynchronous Windows operations.
  auto respond = [](PrimaryWindow browser, views::Checkbox* pin,
                    views::Checkbox* dismiss, bool accept) {
    if (!CanOfferPrimary(browser)) {
      return;
    }
    if (dismiss->GetChecked()) {
      browser->GetProfile()->GetPrefs()->SetBoolean(kPrimaryDismissed, true);
    }
    if (!accept) {
      return;
    }
    if (pin && pin->GetChecked()) {
      browser_util::PinAppToTaskbar(
          ShellUtil::GetBrowserModelId(InstallUtil::IsPerUserInstall()),
          kPrimaryPinChannel, base::DoNothing());
    }
    // The platform worker opens Windows Default Apps. Do not change file
    // or protocol associations directly.
    base::MakeRefCounted<shell_integration::DefaultBrowserWorker>()
        ->StartSetAsDefault(base::DoNothing());
  };
  dialog->SetAcceptCallback(base::BindOnce(respond, browser,
      base::Unretained(pin), base::Unretained(dismiss), true));
  dialog->SetCancelCallback(base::BindOnce(respond, browser,
      base::Unretained(pin), base::Unretained(dismiss), false));
  auto* buttons = dialog.get();
  auto* widget = constrained_window::CreateBrowserModalDialogViews(
      std::move(dialog), window->GetNativeWindow());
  // The button row belongs to the client view created by the widget.
  buttons->SetButtonRowInsets(gfx::Insets::TLBR(0, 24, 22, 24));
  if (auto* ok = buttons->GetOkButton()) {
    ok->SetCornerRadius(10);
    ok->SetBgColorOverride(0xffb6a5ff);
    ok->SetEnabledTextColors(0xff16132a);
  }
  if (auto* cancel = buttons->GetCancelButton()) {
    cancel->SetCornerRadius(10);
  }
  browser->GetProfile()->GetPrefs()->SetTime(kPrimaryLastShown, base::Time::Now());
  widget->Show();
}

void CheckPrimaryBrowser(PrimaryWindow browser) {
  if (!CanOfferPrimary(browser)) {
    return;
  }
  default_browser::DefaultBrowserManager::From(g_browser_process)
      ->GetDefaultBrowserState(base::BindOnce(
          [](PrimaryWindow window, shell_integration::DefaultWebClientState state) {
            if (state == shell_integration::NOT_DEFAULT && CanOfferPrimary(window)) {
              browser_util::ShouldOfferToPin(
                  ShellUtil::GetBrowserModelId(InstallUtil::IsPerUserInstall()),
                  kPrimaryPinChannel, base::BindOnce(&ShowPrimaryPrompt, window));
            }
          }, browser));
}
}  // namespace

void AddInfoBarsIfNecessary(BrowserWindowInterface* browser,
                            Profile* profile,
                            const base::CommandLine& command,
                            chrome::startup::IsFirstRun,
                            bool is_web_app,
                            bool is_post_crash_launch,
                            bool was_restarted) {
  // In this pinned version only the combined default-browser/pin promotion
  // uses is_first_run. Preserve all other startup and recovery checks.
  AddInfoBarsWithoutPrimaryPrompt(browser, profile, command,
      chrome::startup::IsFirstRun::kYes, is_web_app, is_post_crash_launch,
      was_restarted);
  static bool queued = false;
  if (queued || !browser || !profile || is_web_app || is_post_crash_launch ||
      IsKioskModeEnabled() || IsAutomationEnabled() ||
      command.HasSwitch(switches::kTestType) || command.HasSwitch("headless") ||
      command.HasSwitch(switches::kNoDefaultBrowserCheck) ||
      command.HasSwitch(switches::kNoFirstRun) ||
      !CanOfferPrimary(browser->GetWeakPtr())) {
    return;
  }
  const auto last = profile->GetPrefs()->GetTime(kPrimaryLastShown);
  if (!last.is_null() && base::Time::Now() - last < base::Days(14)) {
    return;
  }
  queued = true;
  base::SequencedTaskRunner::GetCurrentDefault()->PostDelayedTask(
      FROM_HERE, base::BindOnce(&CheckPrimaryBrowser, browser->GetWeakPtr()),
      base::Milliseconds(650));
}
#endif  // BUILDFLAG(IS_WIN)

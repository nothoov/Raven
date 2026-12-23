/* Copyright (c) 2019 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/views/frame/brave_browser_view.h"
// Raven release headers begin
#if BUILDFLAG(IS_WIN)
#include "base/command_line.h"
#include "base/json/json_reader.h"
#include "base/no_destructor.h"
#include "base/timer/timer.h"
#include "base/strings/utf_string_conversions.h"
#include "base/version.h"
#include "brave/components/version_info/version_info.h"
#include "chrome/browser/ui/browser_window/public/global_browser_collection.h"
#include "components/prefs/pref_service.h"
#include "net/base/load_flags.h"
#include "net/base/net_errors.h"
#include "net/base/network_change_notifier.h"
#include "net/http/http_response_headers.h"
#include "net/traffic_annotation/network_traffic_annotation.h"
#include "services/network/public/cpp/resource_request.h"
#include "services/network/public/cpp/shared_url_loader_factory.h"
#include "services/network/public/cpp/simple_url_loader.h"
#include "services/network/public/mojom/url_response_head.mojom.h"
#include "ui/base/mojom/window_open_disposition.mojom.h"
#include "base/base_paths.h"
#include "base/files/file.h"
#include "base/files/file_util.h"
#include "base/files/scoped_temp_dir.h"
#include "base/path_service.h"
#include "base/process/launch.h"
#include "base/task/thread_pool.h"
#include "base/version_info/version_info.h"
#include "chrome/browser/lifetime/application_lifetime.h"
#include "chrome/installer/util/installation_state.h"
#include "chrome/installer/util/app_command.h"
#include "chrome/installer/util/util_constants.h"
#include "crypto/hash.h"
#include "net/url_request/redirect_info.h"
#endif
#if BUILDFLAG(IS_WIN)
#include <windows.h>
#include <bcrypt.h>
#undef LoadAccelerators

#include <array>
#include <string>
#include <string_view>

#include "base/strings/string_number_conversions.h"
#include "base/version.h"

namespace {

// CNG BCRYPT_ECCPUBLIC_BLOB for Raven's P-256 update key. Only this public
// point is shipped. The 1.101.65 installer is signed by the previous key.
constexpr std::string_view kRavenUpdatePublicKeyHex =
    "4543533120000000c110d184601cb6b94816b118035875bb83e1dad309e89365742441c289b2aeced205d893814b675e7a8c599115d66dcfc3696328c4d0e69137bc1fcf0b95bbd6";

bool RavenVerifyUpdateSignature(const std::string& version,
                                int size,
                                const std::string& hash_hex,
                                const std::string& body) {
  constexpr std::string_view kPrefix = "<!-- raven-update-v1:";
  constexpr std::string_view kHex = "0123456789abcdef";
  const auto start = body.find(kPrefix);
  if (start == std::string::npos || version.size() > 32 || size <= 0 ||
      hash_hex.size() != 64 || hash_hex.find_first_not_of(kHex) != std::string::npos) {
    return false;
  }
  const base::Version parsed(version);
  if (!parsed.IsValid() || parsed.components().size() != 3 ||
      parsed.GetString() != version) {
    return false;
  }

  const auto tail = std::string_view(body).substr(start + kPrefix.size());
  if (tail.size() < 132 || tail.substr(128, 4) != " -->" ||
      tail.find(kPrefix) != std::string_view::npos) {
    return false;
  }
  // CNG expects a fixed-width 32-byte r followed by a 32-byte s.
  const auto signature_hex = tail.substr(0, 128);
  std::array<uint8_t, 64> signature;
  std::array<uint8_t, 72> public_key;
  if (signature_hex.find_first_not_of(kHex) != std::string_view::npos ||
      !base::HexStringToSpan(signature_hex, signature) ||
      !base::HexStringToSpan(kRavenUpdatePublicKeyHex, public_key)) {
    return false;
  }

  // ASCII, LF separators including the final LF. Match Sign-Update.ps1.
  std::string payload = "raven-update-v1\n" + version + "\nRaven-" + version +
                        "-Setup-x64.exe\n" + base::NumberToString(size) +
                        "\n" + hash_hex + "\n";
  std::array<uint8_t, 32> digest;
  if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0,
                 reinterpret_cast<PUCHAR>(payload.data()),
                 static_cast<ULONG>(payload.size()), digest.data(),
                 static_cast<ULONG>(digest.size())) != 0) {
    return false;
  }
  BCRYPT_KEY_HANDLE key = nullptr;
  if (BCryptImportKeyPair(BCRYPT_ECDSA_P256_ALG_HANDLE, nullptr,
                          BCRYPT_ECCPUBLIC_BLOB, &key, public_key.data(),
                          static_cast<ULONG>(public_key.size()), 0) != 0) {
    return false;
  }
  const auto status = BCryptVerifySignature(
      key, nullptr, digest.data(), static_cast<ULONG>(digest.size()),
      signature.data(), static_cast<ULONG>(signature.size()), 0);
  BCryptDestroyKey(key);
  return status == 0;
}

}  // namespace
#endif
// Raven release headers end

#include <algorithm>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#if BUILDFLAG(IS_WIN)
#include "content/public/browser/navigation_handle.h"
#endif
#if BUILDFLAG(IS_WIN)
#include "base/functional/callback_helpers.h"
#include "base/time/time.h"
#include "chrome/browser/profiles/profile.h"
#include "components/constrained_window/constrained_window_views.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/navigation_entry.h"
#include "content/public/common/page_type.h"
#include "ui/base/models/dialog_model.h"
#if BUILDFLAG(ENABLE_EXTENSIONS)
#include "chrome/browser/extensions/extension_tab_util.h"
#include "extensions/browser/event_router.h"
#include "extensions/browser/extension_registry.h"
#include "extensions/common/extension_set.h"
#include "extensions/common/mojom/context_type.mojom.h"
#endif
#endif
#if BUILDFLAG(IS_WIN)
#include <string_view>

#include "base/memory/weak_ptr.h"
#include "base/strings/string_number_conversions.h"
#include "chrome/browser/lifetime/application_lifetime.h"
#include "chrome/browser/lifetime/browser_shutdown.h"
#include "chrome/browser/status_icons/status_icon.h"
#include "chrome/browser/status_icons/status_icon_menu_model.h"
#include "chrome/browser/status_icons/status_icon_observer.h"
#include "chrome/browser/status_icons/status_tray.h"
#include "chrome/browser/ui/browser_window/public/profile_browser_collection.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/sessions/content/session_tab_helper.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/paint_vector_icon.h"
#include "ui/views/widget/widget.h"
#endif

#include "base/check.h"
#include "base/feature_list.h"
#include "base/functional/bind.h"
#include "base/task/sequenced_task_runner.h"
#include "brave/browser/brave_browser_features.h"
#include "brave/browser/translate/brave_translate_utils.h"
#include "brave/browser/ui/color/brave_color_id.h"
#include "brave/browser/ui/commands/accelerator_service.h"
#include "brave/browser/ui/commands/accelerator_service_factory.h"
#include "brave/browser/ui/focus_mode/focus_mode_features.h"
#include "brave/browser/ui/focus_mode/focus_mode_utils.h"
#include "brave/browser/ui/page_info/features.h"
#include "brave/browser/ui/sidebar/sidebar_controller.h"
#include "brave/browser/ui/sidebar/sidebar_utils.h"
#include "brave/browser/ui/tabs/brave_tab_prefs.h"
#include "brave/browser/ui/tabs/public/vertical_tab_controller.h"
#include "brave/browser/ui/views/brave_actions/brave_actions_container.h"
#include "brave/browser/ui/views/brave_help_bubble/brave_help_bubble_host_view.h"
#include "brave/browser/ui/views/frame/focus_mode_title_bar_view.h"
#include "brave/browser/ui/views/frame/focus_mode_top_overlay.h"
#include "brave/browser/ui/views/frame/split_view/brave_contents_container_view.h"
#include "brave/browser/ui/views/frame/split_view/brave_multi_contents_view.h"
#include "brave/browser/ui/views/frame/tab_strip_placement_coordinator.h"
#include "brave/browser/ui/views/frame/vertical_tabs/vertical_tab_strip_container_view.h"
#include "brave/browser/ui/views/frame/vertical_tabs/vertical_tab_strip_region_view.h"
#include "brave/browser/ui/views/location_bar/brave_location_bar_view.h"
#include "brave/browser/ui/views/omnibox/brave_omnibox_view_views.h"
#include "brave/browser/ui/views/side_panel/brave_side_panel_resize_area.h"
#include "brave/browser/ui/views/sidebar/sidebar_container_view.h"
#include "brave/browser/ui/views/toolbar/bookmark_button.h"
#include "brave/browser/ui/views/toolbar/brave_toolbar_view.h"
#include "brave/browser/ui/views/toolbar/screenshot_button.h"
#include "brave/browser/ui/window_closing_confirm/window_closing_confirm_controller.h"
#include "brave/common/pref_names.h"
#include "brave/components/brave_vpn/common/buildflags/buildflags.h"
#include "brave/components/brave_wallet/common/buildflags/buildflags.h"
#include "brave/components/commands/common/features.h"
#include "brave/components/constants/pref_names.h"
#include "brave/components/sidebar/browser/constants.h"
#include "brave/components/sidebar/common/features.h"
#include "brave/components/speedreader/common/buildflags/buildflags.h"
#include "brave/components/vector_icons/vector_icons.h"
#include "brave/ui/color/nala/nala_color_id.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/browser/app_mode/app_mode_utils.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/devtools/devtools_ui_controller.h"
#include "chrome/browser/devtools/devtools_window.h"
#include "chrome/browser/ui/actions/chrome_action_id.h"
#include "chrome/browser/ui/bookmarks/bookmark_tab_helper.h"
#include "chrome/browser/ui/browser_actions.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_element_identifiers.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/exclusive_access/exclusive_access_manager.h"
#include "chrome/browser/ui/frame/window_frame_util.h"
#include "chrome/browser/ui/tabs/features.h"
#include "chrome/browser/ui/views/frame/browser_frame_view.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/browser_widget.h"
#include "ui/base/class_property.h"
#include "chrome/browser/ui/views/frame/contents_web_view.h"
#include "chrome/browser/ui/views/frame/horizontal_tab_strip_region_view.h"
#include "chrome/browser/ui/views/frame/layout/browser_view_layout.h"
#include "chrome/browser/ui/views/frame/multi_contents_view.h"
#include "chrome/browser/ui/views/frame/top_container_view.h"
#include "chrome/browser/ui/views/frame/vertical_tab_strip_region_view.h"
#include "chrome/browser/ui/views/side_panel/side_panel.h"
#include "chrome/browser/ui/views/tab_search_bubble_host.h"
#include "chrome/browser/ui/views/tabs/shared/tab_strip_combo_button.h"
#include "chrome/browser/ui/views/tabs/shared/tab_strip_flat_edge_button.h"
#include "chrome/browser/ui/views/tabs/tab_strip.h"
#include "chrome/browser/ui/views/toolbar/browser_app_menu_button.h"
#include "chrome/browser/ui/web_applications/app_browser_controller.h"
#include "chrome/common/pref_names.h"
#include "components/javascript_dialogs/tab_modal_dialog_manager.h"
#include "components/omnibox/browser/location_bar_model.h"
#include "components/permissions/permission_request_manager.h"
#include "components/tabs/public/tab_interface.h"
#include "components/web_modal/web_contents_modal_dialog_manager.h"
#include "content/public/browser/page_navigator.h"
#include "content/public/browser/web_contents.h"
#include "extensions/buildflags/buildflags.h"
#include "third_party/blink/public/common/input/web_mouse_event.h"
#include "ui/base/accelerators/accelerator.h"
#include "ui/base/accelerators/accelerator_manager.h"
#include "ui/base/hit_test.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/display/screen.h"
#include "ui/events/event.h"
#include "ui/events/event_observer.h"
#include "ui/views/border.h"
#include "ui/views/bubble/bubble_dialog_delegate_view.h"
#include "ui/views/controls/native/native_view_host.h"
#include "ui/views/event_monitor.h"
#include "ui/views/layout/fill_layout.h"
#include "ui/views/view_class_properties.h"
#if BUILDFLAG(IS_WIN) && BUILDFLAG(ENABLE_EXTENSIONS)
#include "chrome/browser/extensions/extension_view_host.h"
#include "chrome/browser/extensions/extension_view_host_factory.h"
#include "chrome/browser/ui/views/extensions/extension_popup.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/weak_document_ptr.h"
#include "extensions/browser/permissions/active_tab_permission_granter.h"
#include "extensions/common/extension.h"
#include "extensions/common/manifest.h"
#include "ui/views/bubble/bubble_anchor.h"
#include "ui/views/view_tracker.h"
#endif
#include "ui/views/view_utils.h"

#if BUILDFLAG(ENABLE_EXTENSIONS)
#include "brave/browser/ui/views/brave_actions/brave_shields_action_view.h"
#include "brave/browser/ui/views/brave_actions/brave_shields_toolbar_button.h"
#endif

#if BUILDFLAG(ENABLE_BRAVE_VPN)
#include "brave/browser/ui/views/toolbar/brave_vpn_button.h"
#include "brave/components/brave_vpn/common/pref_names.h"
#endif

#if BUILDFLAG(ENABLE_SPEEDREADER)
#include "brave/browser/ui/speedreader/speedreader_tab_helper.h"
#include "brave/browser/ui/views/speedreader/reader_mode_bubble.h"
#include "brave/browser/ui/views/speedreader/reader_mode_toolbar_view.h"
#endif

namespace {

DEFINE_UI_CLASS_PROPERTY_KEY(bool, kRavenFloatingPlayer, false)

// Exposed for testing.
constexpr float kBraveMinimumContrastRatioForOutlines = 1.0816f;

std::optional<bool> g_download_confirm_return_allow_for_testing;

bool IsUnsupportedCommand(int command_id, BrowserWindowInterface* browser) {
  return IsRunningInForcedAppMode() &&
         !IsCommandAllowedInAppMode(
             command_id,
             browser->GetType() == BrowserWindowInterface::Type::TYPE_POPUP);
}

}  // namespace

// static
void BraveBrowserView::SetDownloadConfirmReturnForTesting(bool allow) {
  g_download_confirm_return_allow_for_testing = allow;
}

#if BUILDFLAG(IS_WIN)
// Owned exclusively by the mini player view. No process keep-alive, audio
// capture or extra tab is created. The page remains in its original window.
class BraveBrowserView::RavenPlayerTray final
    : public StatusIconObserver,
      public StatusIconMenuModel::Delegate {
 public:
  RavenPlayerTray(views::Widget* widget, int tab_id)
      : player_(widget->GetWeakPtr()), tab_id_(tab_id) {}

  ~RavenPlayerTray() override {
    weak_.InvalidateWeakPtrs();
    if (icon_) {
      icon_->RemoveObserver(this);
      menu_ = nullptr;
      StatusIcon* icon = icon_.get();
      icon_ = nullptr;
      tray_->RemoveStatusIcon(icon);
    }
    // Close, navigation and extension unload must not strand a hidden
    // browser. Wait until the closing window's teardown has unwound.
    if (hidden_ && !Quitting()) {
      base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
          FROM_HERE, base::BindOnce(&RavenPlayerTray::RevealOwner, hidden_));
    }
  }

  static bool Quitting() {
    return browser_shutdown::IsTryingToQuit() ||
           browser_shutdown::HasShutdownStarted();
  }

  int tab_id() const { return tab_id_; }

  // Only Keep playing can give this popup responsibility for a hidden
  // browser. Once the user returns to the website, X closes just the popup
  // and its icon. Explicit minimize is handled separately below.
  bool CloseToTray(Profile* profile) {
    if (closing_ || !player_ || player_->IsClosed() || Quitting() ||
        !hidden_ || hidden_->IsClosed() || hidden_->IsVisible() ||
        hidden_->IsMinimized()) {
      return false;
    }
    auto* windows = ProfileBrowserCollection::GetForProfile(profile);
    if (!windows) {
      return false;
    }
    // The source tab may have moved or closed since the window was hidden.
    bool owns_source = false;
    windows->ForEach([&](BrowserWindowInterface* other) {
      if (other->GetProfile() != profile || other->IsDeleteScheduled() ||
          other->GetType() != BrowserWindowInterface::Type::TYPE_NORMAL) {
        return true;
      }
      auto* view = BraveBrowserView::GetBrowserViewForBrowser(other);
      if (!view || view->GetWidget() != hidden_.get()) {
        return true;
      }
      auto* model = other->GetTabStripModel();
      if (!model || model->closing_all()) {
        return false;
      }
      for (int i = 0; i < model->count(); ++i) {
        auto* tab = model->GetWebContentsAt(i);
        if (sessions::SessionTabHelper::IdForTab(tab).id() == tab_id_ &&
            !tab->IsBeingDestroyed() && !tab->IsCrashed() &&
            tab->GetLastCommittedURL().SchemeIsHTTPOrHTTPS()) {
          owns_source = true;
          break;
        }
      }
      return false;
    });
    if (!owns_source || !EnsureIcon()) {
      return false;
    }
    player_->Hide();
    return true;
  }

  bool HideOwner(views::Widget* widget) {
    if (!player_ || player_->IsClosed() || !EnsureIcon()) {
      return false;
    }
    if (hidden_ && hidden_.get() != widget && !hidden_->IsVisible()) {
      return false;
    }
    hidden_ = widget->GetWeakPtr();
    menu_->SetCommandIdEnabled(kBrowser, true);
    // A previously minimized player should appear again on Keep playing.
    ExecuteCommand(kPlayer, 0);
    widget->Hide();
    return true;
  }

  void Minimized() {
    // Never call Hide inside Windows' WM_SIZE handler. Recheck the player
    // after the native minimize transaction and any intervening restore.
    base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&RavenPlayerTray::HideIfMinimized,
                                  weak_.GetWeakPtr()));
  }

  void OnStatusIconClicked() override { ExecuteCommand(kPlayer, 0); }

  void ExecuteCommand(int command_id, int) override {
    // The Windows icon and menu own the dispatch stack until this returns.
    base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&RavenPlayerTray::RunCommand,
                                  weak_.GetWeakPtr(), command_id));
  }

 private:
  enum Command { kPlayer = 1, kBrowser, kClosePlayer, kExit };

  static void RevealOwner(base::WeakPtr<views::Widget> widget) {
    if (widget && !widget->IsClosed() && !widget->IsVisible() && !Quitting()) {
      widget->ShowInactive();
    }
  }

  void RunCommand(int command_id) {
    if (Quitting()) {
      return;
    }
    if (command_id == kExit) {
      // Use the normal exit path including beforeunload and download prompts.
      chrome::AttemptExit();
      return;
    }
    auto widget = command_id == kBrowser ? hidden_ : player_;
    if (!widget || widget->IsClosed()) {
      return;
    }
    if (command_id == kClosePlayer) {
      closing_ = true;
      RevealOwner(hidden_);
      widget->Close();
      return;
    }
    if (widget->IsMinimized()) {
      widget->Restore();
    }
    if (widget && !widget->IsClosed()) {
      widget->Show();
    }
    if (widget && !widget->IsClosed()) {
      widget->Activate();
    }
  }

  void HideIfMinimized() {
    if (player_ && !player_->IsClosed() && player_->IsMinimized() &&
        !Quitting() && EnsureIcon()) {
      player_->Hide();
    }
  }

  bool EnsureIcon() {
    if (icon_) {
      return true;
    }
    // A dedicated Windows tray owns the icon and its Shell message window.
    // It re-registers the icon on Explorer restart and dies with the player.
    tray_ = StatusTray::Create();
    if (!tray_) {
      return false;
    }
    icon_ = tray_->CreateStatusIcon(
        StatusTray::OTHER_ICON,
        gfx::CreateVectorIcon(kAppMenuColorIcon, 32, 0xffc1afff),
        u"Raven Player");
    if (!icon_) {
      return false;
    }
    auto menu = std::make_unique<StatusIconMenuModel>(this);
    menu->AddItem(kPlayer, u"Show Player");
    menu->AddItem(kBrowser, u"Show Raven");
    menu->SetCommandIdEnabled(kBrowser, false);
    menu->AddSeparator(ui::NORMAL_SEPARATOR);
    menu->AddItem(kClosePlayer, u"Close Player");
    menu->AddItem(kExit, u"Exit Raven");
    menu_ = menu.get();
    icon_->SetContextMenu(std::move(menu));
    icon_->AddObserver(this);
    return true;
  }

  base::WeakPtr<views::Widget> player_;
  base::WeakPtr<views::Widget> hidden_;
  const int tab_id_;
  bool closing_ = false;
  std::unique_ptr<StatusTray> tray_;
  raw_ptr<StatusIcon> icon_ = nullptr;
  raw_ptr<StatusIconMenuModel> menu_ = nullptr;
  base::WeakPtrFactory<RavenPlayerTray> weak_{this};
};

void BraveBrowserView::OnWidgetShowStateChanged(views::Widget* widget) {
  BrowserView::OnWidgetShowStateChanged(widget);
  if (raven_player_tray_ && widget == GetWidget() && widget->IsMinimized()) {
    raven_player_tray_->Minimized();
  } else if (widget == GetWidget() &&
             (raven_player_tray_ || widget->IsMinimized()) &&
             (browser()->GetType() == BrowserWindowInterface::Type::TYPE_POPUP ||
              browser()->GetType() == BrowserWindowInterface::Type::TYPE_APP_POPUP)) {
    base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&BraveBrowserView::RefreshRavenPlayerWindow,
                                  weak_ptr_.GetWeakPtr()));
  }
}

void BraveBrowserView::DidFinishNavigation(content::NavigationHandle* navigation) {
  BrowserView::DidFinishNavigation(navigation);
  if (navigation->IsInPrimaryMainFrame() && navigation->HasCommitted() &&
      (browser()->GetType() == BrowserWindowInterface::Type::TYPE_POPUP ||
       browser()->GetType() == BrowserWindowInterface::Type::TYPE_APP_POPUP)) {
    // App popups can commit without a toolbar notification. Wait for the
    // widget to settle, then re-read the active document, never a pending URL.
    base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&BraveBrowserView::RefreshRavenPlayerWindow,
                                  weak_ptr_.GetWeakPtr()));
  }
}

void BraveBrowserView::RefreshRavenPlayerWindow() {
  if (!GetWidget() || GetWidget()->IsClosed() || RavenPlayerTray::Quitting() ||
      browser()->IsDeleteScheduled()) {
    return;
  }
  auto* contents = GetActiveWebContents();
  if (!contents || contents->IsBeingDestroyed()) {
    return;
  }
  const GURL& url = contents->GetLastCommittedURL();
  if (!raven_player_tray_ &&
      (!url.SchemeIs("chrome-extension") ||
       url.host() != "mnojpmjdmbbfmejpflffifhffcmidifd" ||
       url.path() != "/audio.html" || !url.query().starts_with("mini="))) {
    return;
  }
  // Reuse the regular URL validation and tray setup. This also releases a
  // previously hidden owner if this popup has navigated away from the player.
  UpdateToolbar(contents);
  if (raven_player_tray_ && GetWidget() && !GetWidget()->IsMinimized() &&
      GetWidget()->GetZOrderLevel() != ui::ZOrderLevel::kFloatingWindow) {
    GetWidget()->SetZOrderLevel(ui::ZOrderLevel::kFloatingWindow);
  }
}

namespace {
constexpr int kRavenPopupChecks = 100;

// Prefer audible music over a silent background video. Break ties in favor
// of the foreground tab. Only ordinary website tabs can be controlled.
int RavenPlaybackScore(content::WebContents* contents, bool foreground) {
  if (!contents || contents->IsBeingDestroyed() || contents->IsCrashed() ||
      !contents->GetLastCommittedURL().SchemeIsHTTPOrHTTPS()) {
    return 0;
  }
  if (contents->IsCurrentlyAudible()) {
    return foreground ? 4 : 3;
  }
  if (contents->GetCurrentlyPlayingVideoCount() > 0) {
    return foreground ? 2 : 1;
  }
  return 0;
}

// Use the same restricted commands.onCommand event and tab scrubbing as
// Chromium's extension_keybinding_registry.cc. Only the Raven component
// receives the event. Do not run code in or grant permissions to the site.
bool RavenPlayerCommand(Profile* profile,
                        content::WebContents* source,
                        const char* command = "raven-keep-playing") {
#if BUILDFLAG(ENABLE_EXTENSIONS)
  constexpr char kPlayerExtension[] = "mnojpmjdmbbfmejpflffifhffcmidifd";
  constexpr char kOnCommand[] = "commands.onCommand";
  auto* registry = extensions::ExtensionRegistry::Get(profile);
  auto* router = extensions::EventRouter::Get(profile);
  if (!registry || !router ||
      !router->ExtensionHasEventListener(kPlayerExtension, kOnCommand)) {
    return false;
  }
  const auto* extension =
      registry->enabled_extensions().GetByID(kPlayerExtension);
  if (!extension || !source) {
    return extension != nullptr;
  }
  using TabUtil = extensions::ExtensionTabUtil;
  auto scrub = TabUtil::GetScrubTabBehavior(
      extension, extensions::mojom::ContextType::kPrivilegedExtension, source);
  auto args = base::MakeRefCounted<extensions::EventArgs>();
  args->data.Append(command);
  args->data.Append(TabUtil::CreateTabObject(source, scrub, extension).ToValue());
  auto event = std::make_unique<extensions::Event>(
      extensions::events::COMMANDS_ON_COMMAND, kOnCommand, std::move(args),
      profile);
  if (std::string_view(command) == "raven-player") {
    event->user_gesture = extensions::EventRouter::UserGestureState::kEnabled;
  }
  router->DispatchEventToExtension(kPlayerExtension, std::move(event));
  return true;
#else
  return false;
#endif
}
}  // namespace

bool BraveBrowserView::HideRavenPlaybackWindow() {
  if (!GetWidget() || !GetWidget()->IsVisible() || GetWidget()->IsClosed() ||
      RavenPlayerTray::Quitting() || browser()->IsDeleteScheduled()) {
    return false;
  }
  auto* tabs = browser()->GetTabStripModel();
  if (!tabs || tabs->empty() || tabs->closing_all()) {
    return false;
  }
  if (raven_player_tray_) {
    return raven_player_tray_->CloseToTray(browser()->GetProfile());
  }
  if (browser()->GetType() != BrowserWindowInterface::Type::TYPE_NORMAL ||
      browser()->GetProfile()->IsOffTheRecord()) {
    return false;
  }
  if (raven_playback_dialog_ && !raven_playback_dialog_->IsClosed()) {
    raven_playback_dialog_->Activate();
    return true;
  }
  if (raven_opening_player_) {
    return true;
  }
  content::WebContents* selected = nullptr;
  int best = 0;
  for (int i = 0; i < tabs->count(); ++i) {
    auto* candidate = tabs->GetWebContentsAt(i);
    const int score =
        RavenPlaybackScore(candidate, candidate == tabs->GetActiveWebContents());
    if (score > best) {
      best = score;
      selected = candidate;
    }
  }
  if (!selected || !RavenPlayerCommand(browser()->GetProfile(), nullptr)) {
    return false;
  }
  ShowRavenPlaybackPrompt(selected, false);
  return true;
}

void BraveBrowserView::ShowRavenPlaybackPrompt(content::WebContents* source,
                                               bool retry) {
  auto weak = weak_ptr_.GetWeakPtr();
  auto model = ui::DialogModel::Builder()
      .SetIcon(ui::ImageModel::FromImageSkia(
          gfx::CreateVectorIcon(kAppMenuColorIcon, 32, 0xffc1afff)))
      .SetTitle(retry ? u"Raven Player couldn't open" : u"Keep playing?")
      .AddParagraph(ui::DialogModelLabel(
          retry ? u"Your window is still open. Try opening the player again "
                  u"or cancel to go back to your tabs."
                : u"Keep this window open in the background and control "
                  u"playback with Raven Player. Exit Raven closes all windows."))
      .AddOkButton(
          base::BindOnce(&BraveBrowserView::RavenKeepPlaying, weak,
                         source->GetWeakPtr(), kRavenPopupChecks),
          ui::DialogModel::Button::Params().SetLabel(
              retry ? u"Try again" : u"Keep playing"))
      .AddCancelButton(base::DoNothing(),
                       ui::DialogModel::Button::Params().SetLabel(u"Cancel"))
      .AddExtraButton(
          base::IgnoreArgs<const ui::Event&>(base::BindRepeating(
              &BraveBrowserView::ExitFromRavenPlaybackPrompt, weak)),
          ui::DialogModel::Button::Params().SetLabel(u"Exit Raven"))
      .DisableCloseOnDeactivate()
      .OverrideDefaultButton(ui::mojom::DialogButton::kNone)
      .Build();
  auto* dialog = constrained_window::ShowBrowserModal(
      std::move(model), GetWidget()->GetNativeWindow());
  if (dialog && weak) {
    weak->raven_playback_dialog_ = dialog->GetWeakPtr();
  }
}

void BraveBrowserView::ExitFromRavenPlaybackPrompt() {
  if (raven_playback_dialog_ && !raven_playback_dialog_->IsClosed()) {
    raven_playback_dialog_->Close();
    base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&chrome::AttemptExit));
  }
}

void BraveBrowserView::RavenKeepPlaying(
    base::WeakPtr<content::WebContents> source, int attempts_left) {
  raven_opening_player_ = false;
  if (!source || !GetWidget() || !GetWidget()->IsVisible() ||
      GetWidget()->IsClosed() || RavenPlayerTray::Quitting() ||
      browser()->IsDeleteScheduled() || source->IsBeingDestroyed()) {
    return;
  }
  auto* tabs = browser()->GetTabStripModel();
  auto* profile = browser()->GetProfile();
  auto* windows = ProfileBrowserCollection::GetForProfile(profile);
  if (!windows || !tabs || tabs->closing_all() ||
      tabs->GetIndexOfWebContents(source.get()) == TabStripModel::kNoTab ||
      !source->GetLastCommittedURL().SchemeIsHTTPOrHTTPS()) {
    return;
  }
  const int tab_id = sessions::SessionTabHelper::IdForTab(source.get()).id();
  if (tab_id <= 0) {
    return;
  }
  // Leave the source visible until the extension's exact mini URL commits.
  // A second browser's player or a failed/disabled extension never suffices.
  RavenPlayerTray* player = nullptr;
  windows->ForEach(
      [&](BrowserWindowInterface* other) {
        if ((other->GetType() != BrowserWindowInterface::Type::TYPE_POPUP &&
             other->GetType() != BrowserWindowInterface::Type::TYPE_APP_POPUP) ||
            other->IsDeleteScheduled() ||
            other->GetProfile() != profile) {
          return true;
        }
        auto* view = BraveBrowserView::GetBrowserViewForBrowser(other);
        if (!view) {
          return true;
        }
        auto* popup = other->GetTabStripModel()->GetActiveWebContents();
        if (!popup || popup->IsBeingDestroyed() || popup->IsCrashed()) {
          return true;
        }
        auto* entry = popup->GetController().GetLastCommittedEntry();
        if (!entry || entry->GetPageType() != content::PAGE_TYPE_NORMAL) {
          return true;
        }
        // An extension app popup can commit without a toolbar notification.
        // Recheck only the browser-owned media document for this tab.
        const GURL& url = popup->GetLastCommittedURL();
        if (!url.SchemeIs("chrome-extension") ||
            url.host() != "mnojpmjdmbbfmejpflffifhffcmidifd" ||
            url.path() != "/audio.html" ||
            url.query() != "mini=" + base::NumberToString(tab_id)) {
          return true;
        }
        if (!view->raven_player_tray_) {
          view->UpdateToolbar(popup);
        }
        if (!view->raven_player_tray_ ||
            view->raven_player_tray_->tab_id() != tab_id) {
          return true;
        }
        player = view->raven_player_tray_.get();
        return false;
      });
  // Always unwind the native dialog's accept callback before hiding its
  // owner. Queue at most one open request, then wait up to ten seconds.
  if (attempts_left < kRavenPopupChecks && player) {
    if (!player->HideOwner(GetWidget())) {
      ShowRavenPlaybackPrompt(source.get(), true);
    }
    return;
  }
  if (attempts_left == kRavenPopupChecks && !player &&
      !RavenPlayerCommand(profile, source.get())) {
    attempts_left = 1;
  }
  if (attempts_left <= 0) {
    ShowRavenPlaybackPrompt(source.get(), true);
    return;
  }
  raven_opening_player_ = true;
  base::SequencedTaskRunner::GetCurrentDefault()->PostDelayedTask(
      FROM_HERE, base::BindOnce(&BraveBrowserView::RavenKeepPlaying,
                                weak_ptr_.GetWeakPtr(), source,
                                attempts_left - 1),
      base::Milliseconds(100));
}
#endif  // BUILDFLAG(IS_WIN)

class BraveBrowserView::BrowserWindowMouseEventHandler
    : public ui::EventObserver {
 public:
  explicit BrowserWindowMouseEventHandler(BraveBrowserView* browser_view)
      : browser_view_(browser_view) {
    auto* widget = browser_view_->GetWidget();
    CHECK(widget && widget->GetNativeWindow());

    // Use a window-scoped monitor so that mouse moves in other browser
    // windows don't get handled here. An application-wide monitor was used
    // previously to also get events when the browser widget is inactive
    // while an overlay widget is focused (ex, immersive mode on macOS), but
    // that observes mouse moves across *all* browser windows in the process,
    // causing hover-expand (vertical tabs/sidebar) to trigger in every open
    // window instead of just the one being hovered. See AddOverlayWidget()
    // for how the overlay-widget case is handled instead.
    monitor_ = views::EventMonitor::CreateWindowMonitor(
        this, widget->GetNativeWindow(), {ui::EventType::kMouseMoved});
  }

  ~BrowserWindowMouseEventHandler() override = default;

  BrowserWindowMouseEventHandler(const BrowserWindowMouseEventHandler&) =
      delete;
  BrowserWindowMouseEventHandler& operator=(
      const BrowserWindowMouseEventHandler&) = delete;

  // Adds a window-scoped monitor for an overlay widget belonging to this same
  // browser window (ex, immersive-fullscreen overlay widgets on macOS), so
  // that hover-expand keeps working while the overlay widget is focused
  // instead of the main browser widget.
  void AddOverlayWidget(views::Widget* overlay_widget) {
    if (!overlay_widget || !overlay_widget->GetNativeWindow()) {
      return;
    }
    overlay_monitors_.push_back(views::EventMonitor::CreateWindowMonitor(
        this, overlay_widget->GetNativeWindow(), {ui::EventType::kMouseMoved}));
  }

 private:
  // ui::EventObserver overrides:
  void OnEvent(const ui::Event& event) override {
    if (event.type() == ui::EventType::kMouseMoved) {
      browser_view_->HandleBrowserWindowMouseEvent(*event.AsMouseEvent());
      return;
    }
  }

  raw_ptr<BraveBrowserView> browser_view_ = nullptr;
  std::unique_ptr<views::EventMonitor> monitor_;
  std::vector<std::unique_ptr<views::EventMonitor>> overlay_monitors_;
};

class BraveBrowserView::TabCyclingEventHandler : public ui::EventObserver,
                                                 public views::WidgetObserver {
 public:
  explicit TabCyclingEventHandler(BraveBrowserView* browser_view)
      : browser_view_(browser_view) {
    Start();
  }

  ~TabCyclingEventHandler() override { Stop(); }

  TabCyclingEventHandler(const TabCyclingEventHandler&) = delete;
  TabCyclingEventHandler& operator=(const TabCyclingEventHandler&) = delete;

 private:
  // ui::EventObserver overrides:
  void OnEvent(const ui::Event& event) override {
    if (event.type() == ui::EventType::kKeyReleased &&
        event.AsKeyEvent()->key_code() == ui::VKEY_CONTROL) {
      // Ctrl key was released, stop the tab cycling
      Stop();
      return;
    }

    if (event.type() == ui::EventType::kMousePressed) {
      Stop();
    }
  }

  // views::WidgetObserver overrides:
  void OnWidgetActivationChanged(views::Widget* widget, bool active) override {
    // We should stop cycling if other application gets active state.
    if (!active) {
      Stop();
    }
  }

  // Handle Browser widget closing while tab Cycling is in-progress.
  void OnWidgetClosing(views::Widget* widget) override { Stop(); }

  void Start() {
    // Add the event handler
    auto* widget = browser_view_->GetWidget();
    if (widget->GetNativeWindow()) {
      monitor_ = views::EventMonitor::CreateWindowMonitor(
          this, widget->GetNativeWindow(),
          {ui::EventType::kMousePressed, ui::EventType::kKeyReleased});
    }

    widget->AddObserver(this);
  }

  void Stop() {
    if (!monitor_.get()) {
      // We already stopped
      return;
    }

    // Remove event handler
    auto* widget = browser_view_->GetWidget();
    monitor_.reset();
    widget->RemoveObserver(this);
    browser_view_->StopTabCycling();
  }

  raw_ptr<BraveBrowserView> browser_view_ = nullptr;
  std::unique_ptr<views::EventMonitor> monitor_;
};

#if BUILDFLAG(IS_WIN)
namespace {
BraveBrowserView* RavenMediaWindow(BrowserWindowInterface* browser) {
  if (!browser || browser_shutdown::IsTryingToQuit() ||
      browser_shutdown::HasShutdownStarted() || browser->IsDeleteScheduled() ||
      browser->GetType() != BrowserWindowInterface::Type::TYPE_NORMAL ||
      browser->GetProfile()->IsOffTheRecord() ||
      browser->GetProfile()->IsGuestSession()) {
    return nullptr;
  }
  auto* view = BraveBrowserView::GetBrowserViewForBrowser(browser);
  if (!view || !view->GetWidget() || view->GetWidget()->IsClosed() ||
      !view->GetWidget()->IsActive()) {
    return nullptr;
  }
  return view;
}

#if BUILDFLAG(ENABLE_EXTENSIONS)
const extensions::Extension* RavenMediaComponent(Profile* profile,
                                                  bool audio) {
  auto* registry = extensions::ExtensionRegistry::Get(profile);
  if (!registry) {
    return nullptr;
  }
  const auto* extension = registry->enabled_extensions().GetByID(
      audio ? "ddobmnjdofcpflbfhpaipoefiamobcgf"
            : "mnojpmjdmbbfmejpflffifhffcmidifd");
  if (!extension ||
      !extensions::Manifest::IsComponentLocation(extension->location())) {
    return nullptr;
  }
  return extension;
}
#endif
}  // namespace

// static
void BraveBrowserView::ShowRavenAudioPopup(BrowserWindowInterface* browser,
                                            views::View* anchor) {
  auto* view = RavenMediaWindow(browser);
  if (view && anchor && anchor->GetWidget() == view->GetWidget() &&
      anchor->IsDrawn()) {
    view->RunRavenMediaAction(anchor);
  }
}

// static
void BraveBrowserView::OpenRavenPlayer(BrowserWindowInterface* browser) {
  if (auto* view = RavenMediaWindow(browser)) {
    view->RunRavenMediaAction(nullptr);
  }
}

void BraveBrowserView::RunRavenMediaAction(views::View* audio_anchor) {
#if BUILDFLAG(ENABLE_EXTENSIONS)
  auto* tabs = browser()->GetTabStripModel();
  auto* tab = tabs && !tabs->closing_all() ? tabs->GetActiveWebContents()
                                          : nullptr;
  if (!tab || tab->IsBeingDestroyed() || !tab->GetPrimaryMainFrame() ||
      (audio_anchor && raven_audio_popup_)) {
    return;
  }
  const auto* extension =
      RavenMediaComponent(browser()->GetProfile(), audio_anchor != nullptr);
  if (!extension) {
    return;
  }

  // Follow Chromium's action permission path for a direct button invocation.
  // A grant can complete after a navigation, tab change or shutdown. Keep
  // neither the anchor nor the original document alive while waiting.
  auto ready = base::BindOnce(
      [](base::WeakPtr<BraveBrowserView> view,
         base::WeakPtr<content::WebContents> source,
         content::WeakDocumentPtr document,
         std::unique_ptr<views::ViewTracker> tracked_anchor) {
        if (!view || !source || source->IsBeingDestroyed() ||
            RavenMediaWindow(view->browser()) != view.get()) {
          return;
        }
        auto* current = view->browser();
        auto* strip = current->GetTabStripModel();
        auto* frame = document.AsRenderFrameHostIfValid();
        if (!strip || strip->closing_all() ||
            strip->GetActiveWebContents() != source.get() ||
            !frame || frame != source->GetPrimaryMainFrame()) {
          return;
        }
        const auto* component =
            RavenMediaComponent(current->GetProfile(), tracked_anchor != nullptr);
        if (!component) {
          return;
        }
        if (!tracked_anchor) {
          RavenPlayerCommand(current->GetProfile(), source.get(), "raven-player");
          return;
        }
        views::View* button = tracked_anchor->view();
        if (!button || button->GetWidget() != view->GetWidget() ||
            !button->IsDrawn() || view->raven_audio_popup_) {
          return;
        }
        // This is Chromium's privileged popup host. It owns focus, sizing,
        // security-dialog checks, tab changes, unload and window.close().
        auto host = extensions::ExtensionViewHostFactory::CreatePopupHost(
            *component, component->GetResourceURL("guard/popup.html"), current);
        if (!host || !host->host_contents()) {
          return;
        }
        view->raven_audio_popup_ = host->host_contents()->GetWeakPtr();
        ExtensionPopup::ShowPopup(current, std::move(host),
                                  views::BubbleAnchor(button),
                                  views::BubbleBorder::TOP_RIGHT,
                                  PopupShowAction::kShow, ShowPopupCallback());
      },
      weak_ptr_.GetWeakPtr(), tab->GetWeakPtr(),
      tab->GetPrimaryMainFrame()->GetWeakDocumentPtr(),
      audio_anchor ? std::make_unique<views::ViewTracker>(audio_anchor) : nullptr);
  auto* granter = extensions::ActiveTabPermissionGranter::FromWebContents(tab);
  if (granter) {
    // SoundCloud can play with no exposed media element. The built-in
    // player owns the audio graph so it survives dismissal of the popup.
    const auto& url = tab->GetLastCommittedURL();
    if (audio_anchor && url.SchemeIs("https") && url.DomainIs("soundcloud.com")) {
      if (const auto* player = RavenMediaComponent(browser()->GetProfile(), false)) {
        granter->GrantIfRequested(player, base::DoNothing());
      }
    }
    granter->GrantIfRequested(extension, std::move(ready));
  } else {
    std::move(ready).Run();
  }
#endif  // BUILDFLAG(ENABLE_EXTENSIONS)
}
#endif  // BUILDFLAG(IS_WIN)

// static
BraveBrowserView* BraveBrowserView::From(BrowserView* view) {
  return views::AsViewClass<BraveBrowserView>(view);
}

// static
const BraveBrowserView* BraveBrowserView::From(const BrowserView* view) {
  return views::AsViewClass<const BraveBrowserView>(view);
}

// static
BraveBrowserView* BraveBrowserView::GetBrowserViewForBrowser(
    const BrowserWindowInterface* browser) {
  return From(BrowserView::GetBrowserViewForBrowser(browser));
}

bool BraveBrowserView::ShouldUseBraveWebViewRoundedCornersForContents(
    const BrowserWindowInterface* browser) {
  if (browser->GetType() != BrowserWindowInterface::Type::TYPE_NORMAL) {
    return false;
  }

  if (browser->GetProfile()->GetPrefs()->GetBoolean(kWebViewRoundedCorners)) {
    return true;
  }

  auto* model = browser->GetTabStripModel();
  if (model->empty()) {
    return false;
  }

  if (TabStripModel::kNoTab == model->active_index()) {
    return false;
  }

  // Use rounded corners when browser view shows split view.
  BrowserView* browser_view = BrowserView::GetBrowserViewForBrowser(browser);
  return browser_view && browser_view->multi_contents_view()->IsInSplitView();
}

// Raven classic menu implementation

#include <memory>
#include <string>
#include <vector>

#include "base/memory/weak_ptr.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/browser/bookmarks/bookmark_model_factory.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/common/pref_names.h"
#include "components/bookmarks/browser/bookmark_model.h"
#include "components/bookmarks/browser/bookmark_node.h"
#include "components/bookmarks/common/bookmark_bar_visibility_state.h"
#include "components/bookmarks/common/bookmark_pref_names.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/navigation_entry.h"
#include "content/public/browser/web_contents.h"
#include "ui/base/accelerators/menu_label_accelerator_util.h"
#include "ui/base/window_open_disposition_utils.h"
#include "ui/gfx/text_elider.h"
#include "ui/menus/simple_menu_model.h"
#include "url/gurl.h"

namespace {

// Created on demand for a single menu opening. No observers or profile data
// need to be retained by the menu bar between openings.
class RavenMenuCommands final : public ui::SimpleMenuModel::Delegate {
 public:
  static std::u16string Title(int slot) {
    switch (slot) {
      case 0: return Text(u"File", u"Datei");
      case 1: return Text(u"Edit", u"Bearbeiten");
      case 2: return Text(u"View", u"Ansicht");
      case 3: return Text(u"History", u"Chronik");
      case 4: return Text(u"Bookmarks", u"Lesezeichen");
      case 5: return Text(u"Profiles", u"Profile");
      case 6: return Text(u"Tools", u"Extras");
      case 7: return Text(u"Help", u"Hilfe");
      default: return {};
    }
  }

  RavenMenuCommands(BrowserWindowInterface* browser, int slot)
      : browser_(browser->GetWeakPtr()), model_(this) {
    switch (slot) {
      case 0:
        Add(IDC_NEW_TAB, u"New tab", u"Neuer Tab");
        Add(IDC_NEW_WINDOW, u"New window", u"Neues Fenster");
        Add(IDC_NEW_INCOGNITO_WINDOW, u"New private window",
            u"Neues privates Fenster");
        Separate();
        Add(IDC_OPEN_FILE, u"Open file…", u"Datei öffnen…");
        Add(IDC_SAVE_PAGE, u"Save page as…", u"Seite speichern unter…");
        Add(IDC_PRINT, u"Print…", u"Drucken…");
        Separate();
        Add(IDC_CLOSE_TAB, u"Close tab", u"Tab schließen");
        Add(IDC_CLOSE_WINDOW, u"Close window", u"Fenster schließen");
        Add(IDC_EXIT, u"Exit Raven", u"Raven beenden");
        break;
      case 1:
        Add(IDC_CUT, u"Cut", u"Ausschneiden");
        Add(IDC_COPY, u"Copy", u"Kopieren");
        Add(IDC_PASTE, u"Paste", u"Einfügen");
        Separate();
        Add(IDC_FIND, u"Find in page…", u"Auf Seite suchen…");
        Add(IDC_FIND_NEXT, u"Find next", u"Weitersuchen");
        Add(IDC_FIND_PREVIOUS, u"Find previous", u"Rückwärts suchen");
        break;
      case 2:
        model_.AddCheckItem(kMenuBar, Text(u"Menu Bar", u"Menüleiste"));
        AddToolbar();
        Separate();
        Add(IDC_ZOOM_PLUS, u"Zoom in", u"Vergrößern");
        Add(IDC_ZOOM_NORMAL, u"Reset zoom", u"Zoom zurücksetzen");
        Add(IDC_ZOOM_MINUS, u"Zoom out", u"Verkleinern");
        Separate();
        Add(IDC_RELOAD, u"Reload", u"Neu laden");
        Add(IDC_FULLSCREEN, u"Full screen", u"Vollbild");
        break;
      case 3:
        Add(IDC_BACK, u"Back", u"Zurück");
        Add(IDC_FORWARD, u"Forward", u"Vorwärts");
        Add(IDC_RESTORE_TAB, u"Reopen closed tab", u"Geschlossenen Tab öffnen");
        Add(IDC_SHOW_HISTORY, u"Show all history", u"Gesamte Chronik anzeigen");
        Add(IDC_CLEAR_BROWSING_DATA, u"Clear browsing data…",
            u"Browserdaten löschen…");
        AddHistory();
        break;
      case 4:
        Add(IDC_BOOKMARK_THIS_TAB, u"Bookmark this tab…",
            u"Lesezeichen für diesen Tab hinzufügen…");
        Add(IDC_BOOKMARK_ALL_TABS, u"Bookmark all tabs…",
            u"Lesezeichen für alle Tabs hinzufügen…");
        Add(IDC_SHOW_BOOKMARK_MANAGER, u"Manage bookmarks",
            u"Lesezeichen verwalten");
        Add(IDC_IMPORT_SETTINGS, u"Import bookmarks and settings…",
            u"Lesezeichen und Einstellungen importieren…");
        AddToolbar();
        AddBookmarks();
        break;
      case 5: {
        auto* profile = browser->GetProfile();
        if (profile->IsGuestSession()) {
          model_.AddTitle(Text(u"Guest", u"Gast"));
        } else if (profile->IsOffTheRecord()) {
          model_.AddTitle(Text(u"Private window", u"Privates Fenster"));
        } else {
          const auto& name = profile->GetPrefs()->GetString(prefs::kProfileName);
          if (!name.empty()) {
            model_.AddTitle(Label(base::UTF8ToUTF16(name)));
          }
        }
        Add(IDC_MANAGE_CHROME_PROFILES, u"Manage profiles", u"Profile verwalten");
        Add(IDC_ADD_NEW_PROFILE, u"Create a profile…", u"Profil erstellen…");
        Add(IDC_OPEN_GUEST_PROFILE, u"Open guest window", u"Gastfenster öffnen");
        break;
      }
      case 6:
        Add(IDC_SHOW_DOWNLOADS, u"Downloads", u"Downloads");
        Add(IDC_MANAGE_EXTENSIONS, u"Extensions", u"Erweiterungen");
        Add(IDC_VIEW_PASSWORDS, u"Passwords", u"Passwörter");
        Separate();
        Add(IDC_TASK_MANAGER_MAIN_MENU, u"Task manager", u"Task-Manager");
        Add(IDC_DEV_TOOLS, u"Developer tools", u"Entwicklerwerkzeuge");
        Add(IDC_VIEW_SOURCE, u"View page source", u"Seitenquelltext anzeigen");
        Separate();
        Add(IDC_OPTIONS, u"Settings", u"Einstellungen");
        break;
      case 7:
        Add(kSupport, u"Raven support on Discord", u"Raven-Support auf Discord");
        Add(IDC_ABOUT, u"About Raven", u"Über Raven");
        break;
    }
  }

  ui::SimpleMenuModel* model() { return &model_; }

  bool IsCommandIdChecked(int id) const override {
    if (!browser_) {
      return false;
    }
    auto* pref = browser_->GetProfile()->GetPrefs();
    if (id == kMenuBar) {
      return pref->GetBoolean("raven.show_menu_bar");
    }
    using State = bookmarks::BookmarkBarVisibilityState;
    const auto mode = static_cast<State>(
        pref->GetInteger(bookmarks::prefs::kBookmarkBarVisibilityState));
    return (id == IDC_BOOKMARK_BAR_SUBMENU_ALWAYS_SHOW &&
            mode == State::kAlwaysShow) ||
           (id == IDC_BOOKMARK_BAR_SUBMENU_ONLY_ON_NTP &&
            mode == State::kOnlyShowOnNtp) ||
           (id == IDC_BOOKMARK_BAR_SUBMENU_ALWAYS_HIDE &&
            mode == State::kAlwaysHide);
  }

  bool IsCommandIdEnabled(int id) const override {
    if (!browser_ || browser_->IsDeleteScheduled()) {
      return false;
    }
    if (id == kMenuBar) {
      return browser_->GetProfile()->GetPrefs()->IsUserModifiablePreference(
          "raven.show_menu_bar");
    }
    if (id == kSupport || (id >= kFolder && id < kFolder + folder_count_) ||
        (id >= kLink && static_cast<size_t>(id - kLink) < links_.size()) ||
        (id >= kHistory && static_cast<size_t>(id - kHistory) < history_.size())) {
      return true;
    }
    return id >= IDC_MinimumLabelValue &&
           chrome::SupportsCommand(browser_.get(), id) &&
           chrome::IsCommandEnabled(browser_.get(), id);
  }

  bool GetAcceleratorForCommandId(int id, ui::Accelerator* key) const override {
    if (!browser_ || id < IDC_MinimumLabelValue) {
      return false;
    }
    auto* view = BrowserView::GetBrowserViewForBrowser(browser_.get());
    return view && view->GetAccelerator(id, key);
  }

  void ExecuteCommand(int id, int flags) override {
    if (!IsCommandIdEnabled(id)) {
      return;
    }
    if (id == kMenuBar) {
      browser_->GetProfile()->GetPrefs()->SetBoolean(
          "raven.show_menu_bar", !IsCommandIdChecked(id));
    } else if (id == kSupport) {
      browser_->OpenGURL(GURL("https://discord.gg/89YeTh3zgB"),
                         ui::mojom::WindowOpenDisposition::kNewForegroundTab);
    } else if (id >= IDC_MinimumLabelValue) {
      chrome::ExecuteCommand(browser_.get(), id);
    } else if (id >= kHistory) {
      const auto& target = history_[id - kHistory];
      auto* tab = browser_->GetTabStripModel()->GetActiveWebContents();
      if (tab && target.index < tab->GetController().GetEntryCount()) {
        auto* entry = tab->GetController().GetEntryAtIndex(target.index);
        if (entry && entry->GetUniqueID() == target.unique_id) {
          tab->GetController().GoToIndex(target.index);
        }
      }
    } else if (id >= kLink) {
      const GURL url = links_[id - kLink];
      browser_->OpenGURL(url, ui::DispositionFromEventFlags(flags));
    }
  }

 private:
  // Reserve separate ranges below browser commands. Never derive an ID from
  // a bookmark title, URL, page data or navigation entry ID.
  static constexpr int kMenuBar = 10;
  static constexpr int kSupport = 11;
  static constexpr int kFolder = 100;
  static constexpr int kLink = 500;
  static constexpr int kHistory = 1000;
  static constexpr int kBookmarkLimit = 150;

  static const char16_t* Text(const char16_t* en, const char16_t* de) {
    const bool german = g_browser_process &&
        g_browser_process->GetApplicationLocale().starts_with("de");
    return german ? de : en;
  }

  static std::u16string Label(const std::u16string& title) {
    return ui::EscapeMenuLabelAmpersands(gfx::TruncateString(
        base::CollapseWhitespace(title, false), 48, gfx::CHARACTER_BREAK));
  }

  void Add(int id, const char16_t* en, const char16_t* de) {
    model_.AddItem(id, Text(en, de));
  }

  void Separate() { model_.AddSeparator(ui::NORMAL_SEPARATOR); }

  ui::SimpleMenuModel* MakeSubmenu() {
    return submenus_.emplace_back(
        std::make_unique<ui::SimpleMenuModel>(this)).get();
  }

  void AddToolbar() {
    auto* toolbar = MakeSubmenu();
    toolbar->AddRadioItem(IDC_BOOKMARK_BAR_SUBMENU_ALWAYS_SHOW,
                          Text(u"Always show", u"Immer anzeigen"), 1);
    toolbar->AddRadioItem(IDC_BOOKMARK_BAR_SUBMENU_ONLY_ON_NTP,
                          Text(u"Only on new tabs", u"Nur in neuen Tabs"), 1);
    toolbar->AddRadioItem(IDC_BOOKMARK_BAR_SUBMENU_ALWAYS_HIDE,
                          Text(u"Never show", u"Nie anzeigen"), 1);
    model_.AddSubMenu(IDC_BOOKMARK_BAR_SUBMENU,
                      Text(u"Bookmarks Toolbar", u"Lesezeichen-Symbolleiste"),
                      toolbar);
  }

  void AddHistory() {
    auto* tab = browser_->GetTabStripModel()->GetActiveWebContents();
    if (!tab) {
      return;
    }
    auto& controller = tab->GetController();
    const int current = controller.GetLastCommittedEntryIndex();
    for (int i = current - 1; i >= 0 && i >= current - 10; --i) {
      auto* entry = controller.GetEntryAtIndex(i);
      if (!entry || entry->GetTitleForDisplay().empty()) {
        continue;
      }
      if (history_.empty()) {
        Separate();
        model_.AddTitle(Text(u"This tab", u"Dieser Tab"));
      }
      model_.AddItem(kHistory + static_cast<int>(history_.size()),
                     Label(entry->GetTitleForDisplay()));
      history_.push_back({i, entry->GetUniqueID()});
    }
  }

  void AddBookmarks() {
    auto* bookmarks_model =
        BookmarkModelFactory::GetForBrowserContext(browser_->GetProfile());
    if (!bookmarks_model || !bookmarks_model->loaded()) {
      return;
    }
    for (auto* root : {bookmarks_model->bookmark_bar_node(),
                       bookmarks_model->other_node(),
                       bookmarks_model->mobile_node()}) {
      if (root && !root->children().empty() && budget_ > 0) {
        Separate();
        model_.AddTitle(Label(root->GetTitle()));
        const size_t first_item = model_.GetItemCount();
        AddFolder(&model_, root, 0);
        if (model_.GetItemCount() == first_item) {
          model_.RemoveItemAt(first_item - 1);
          model_.RemoveItemAt(first_item - 2);
        }
      }
    }
  }

  // Limit work even for large imports. The full collection always remains
  // accessible via Manage bookmarks. Retain URL values, never node pointers.
  void AddFolder(ui::SimpleMenuModel* menu,
                 const bookmarks::BookmarkNode* folder, int depth) {
    for (const auto& child : folder->children()) {
      if (budget_ <= 0) {
        return;
      }
      --budget_;
      if (child->is_folder()) {
        if (depth >= 5 || child->children().empty()) {
          continue;
        }
        auto* nested = MakeSubmenu();
        AddFolder(nested, child.get(), depth + 1);
        if (nested->GetItemCount()) {
          menu->AddSubMenu(kFolder + folder_count_++, Label(child->GetTitle()),
                           nested);
        }
      } else if (child->url().SchemeIsHTTPOrHTTPS() ||
                 child->url().SchemeIsFile()) {
        const auto title = child->GetTitle().empty()
                               ? base::UTF8ToUTF16(child->url().spec())
                               : child->GetTitle();
        menu->AddItem(kLink + static_cast<int>(links_.size()), Label(title));
        links_.push_back(child->url());
      }
    }
  }

  struct HistoryTarget {
    int index;
    int unique_id;
  };
  base::WeakPtr<BrowserWindowInterface> browser_;
  int budget_ = kBookmarkLimit;
  int folder_count_ = 0;
  std::vector<GURL> links_;
  std::vector<HistoryTarget> history_;
  std::vector<std::unique_ptr<ui::SimpleMenuModel>> submenus_;
  ui::SimpleMenuModel model_;
};

}  // namespace

#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/border.h"
#include "ui/views/controls/button/menu_button.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/view_class_properties.h"

namespace {

// Menus are built when opened, so bookmarks and history reflect the active tab.
// Keep the menu models alive until the menu runner has released its delegate.
class RavenMenuBar final : public views::View {
  METADATA_HEADER(RavenMenuBar, views::View)
 public:
  explicit RavenMenuBar(BrowserWindowInterface* browser)
      : browser_(browser->GetWeakPtr()) {
    GetViewAccessibility().SetRole(ax::mojom::Role::kMenuBar);
    const auto& locale = g_browser_process->GetApplicationLocale();
    const bool german = locale == "de" || locale.starts_with("de-");
    GetViewAccessibility().SetName(german ? u"Menüleiste" : u"Menu Bar");
    for (int i = 0; i <= kCount; ++i) {
      auto* button = AddChildView(std::make_unique<views::MenuButton>(
          base::BindRepeating(&RavenMenuBar::Show, base::Unretained(this), i),
          i == kCount ? u"»" : RavenMenuCommands::Title(i)));
      button->SetHorizontalAlignment(gfx::ALIGN_CENTER);
      button->SetBorder(views::CreateEmptyBorder(gfx::Insets::VH(2, 9)));
      button->SetEnabledTextColors(kColorTabForegroundInactiveFrameActive);
      button->SetTextColor(views::Button::STATE_HOVERED, kColorToolbarButtonIcon);
      button->SetTextSubpixelRenderingEnabled(false);
      button->SetFocusBehavior(FocusBehavior::ALWAYS);
      if (i == kCount) {
        const auto* title = german ? u"Weitere Menüs" : u"More menus";
        button->GetViewAccessibility().SetName(title);
        button->SetTooltipText(title);
      }
    }
  }

  gfx::Size GetMinimumSize() const override { return gfx::Size(44, 32); }
  gfx::Size CalculatePreferredSize(const views::SizeBounds&) const override {
    int w = 12;
    for (int i = 0; i < kCount; ++i)
      w += children()[i]->GetPreferredSize().width();
    return gfx::Size(w, 32);
  }

  void Layout(PassKey) override {
    const int more = 34;
    int x = 6;
    first_hidden_ = kCount;
    for (int i = 0; i < kCount; ++i) {
      auto* child = children()[i].get();
      const int w = child->GetPreferredSize().width();
      if (x + w + (i + 1 < kCount ? more : 0) > width())
        first_hidden_ = std::min(i, first_hidden_);
      child->SetVisible(i < first_hidden_);
      if (i < first_hidden_) {
        child->SetBounds(x, 2, w, height() - 4);
        x += w;
      }
    }
    auto* overflow = children().back().get();
    overflow->SetVisible(first_hidden_ < kCount);
    if (overflow->GetVisible())
      overflow->SetBounds(x, 2, std::min(more, std::max(0, width() - x)), height() - 4);
  }

 private:
  static constexpr int kCount = 8;

  void Show(int slot, const ui::Event& event) {
    if (!browser_ || !GetWidget() || (runner_ && runner_->IsRunning()))
      return;
    runner_.reset();
    overflow_.reset();
    commands_.clear();
    if (slot == kCount) {
      overflow_ = std::make_unique<ui::SimpleMenuModel>(nullptr);
      for (int i = first_hidden_; i < kCount; ++i) {
        commands_.push_back(std::make_unique<RavenMenuCommands>(browser_.get(), i));
        overflow_->AddSubMenu(8000 + i, RavenMenuCommands::Title(i), commands_.back()->model());
      }
    } else {
      commands_.push_back(std::make_unique<RavenMenuCommands>(browser_.get(), slot));
    }
    if (commands_.empty())
      return;
    auto* button = static_cast<views::MenuButton*>(children()[slot].get());
    runner_ = std::make_unique<views::MenuRunner>(
        overflow_ ? overflow_.get() : commands_.front()->model(),
        views::MenuRunner::HAS_MNEMONICS);
    runner_->RunMenuAt(GetWidget(), button->button_controller(),
                       button->GetBoundsInScreen(), views::MenuAnchorPosition::kTopLeft,
                       event.IsKeyEvent() ? ui::mojom::MenuSourceType::kKeyboard
                                          : ui::mojom::MenuSourceType::kMouse);
  }

  base::WeakPtr<BrowserWindowInterface> browser_;
  int first_hidden_ = kCount;
  std::vector<std::unique_ptr<RavenMenuCommands>> commands_;
  std::unique_ptr<ui::SimpleMenuModel> overflow_;
  std::unique_ptr<views::MenuRunner> runner_;
};

BEGIN_METADATA(RavenMenuBar)
END_METADATA

}  // namespace

namespace {
DEFINE_UI_CLASS_PROPERTY_KEY(bool, kRavenClassicMenu, false)
}  // namespace

// Only the main frame's direct children can be part of the title bar.
views::View* BraveBrowserView::RavenMenuFor(views::View* owner) {
  if (owner) {
    for (const auto& child : owner->children()) {
      if (child->GetProperty(kRavenClassicMenu))
        return child.get();
    }
  }
  return nullptr;
}

void BraveBrowserView::UpdateRavenMenuBar() {
  const bool enabled = GetProfile()->GetPrefs()->GetBoolean("raven.show_menu_bar");
  auto* bar = RavenMenuFor(this);
  if (!bar && enabled) {
    bar = AddChildView(std::make_unique<RavenMenuBar>(browser()));
    bar->SetProperty(kRavenClassicMenu, true);
  }
  if (bar) {
    bar->SetEnabled(enabled);
    if (!enabled)
      bar->SetVisible(false);
    InvalidateLayout();
  }
}

// End Raven classic menu implementation

BraveBrowserView::BraveBrowserView(BrowserWindowInterface* browser)
    : BrowserView(browser) {
  CHECK(multi_contents_view_);

  // Upstream doesn't set icon because kFeatureTitleBar is not supported by
  // default via WindowFeatureController::SupportsWindowfeatures. In brave, we
  // support kFeatureTitleBar so it's set to true when browser is launched with
  // vertical tab mode. Set to false as we don't want to icon in title bar.
  if (browser_->GetType() == BrowserWindowInterface::Type::TYPE_NORMAL) {
    SetShowIcon(false);
  }

  tab_strip_placement_ = std::make_unique<TabStripPlacementCoordinator>(
      base::PassKey<BraveBrowserView>(), browser,
      horizontal_tab_strip_region_view_);

  compact_horizontal_tabs_.Init(
      brave_tabs::kCompactHorizontalTabs, g_browser_process->local_state(),
      base::BindRepeating(&BraveBrowserView::OnCompactModePrefChanged,
                          base::Unretained(this)));

  pref_change_registrar_.Init(GetProfile()->GetPrefs());
  if (browser_->GetType() == BrowserWindowInterface::Type::TYPE_NORMAL) {
    pref_change_registrar_.Add(
        "raven.show_menu_bar",
        base::BindRepeating(&BraveBrowserView::UpdateRavenMenuBar, base::Unretained(this)));
    UpdateRavenMenuBar();
  }

  pref_change_registrar_.Add(
      kWebViewRoundedCorners,
      base::BindRepeating(&BraveBrowserView::OnPreferenceChanged,
                          base::Unretained(this)));

  pref_change_registrar_.Add(
      brave_tabs::kVerticalTabsEnabled,
      base::BindRepeating(&BraveBrowserView::OnPreferenceChanged,
                          base::Unretained(this)));

#if BUILDFLAG(ENABLE_BRAVE_VPN)
  pref_change_registrar_.Add(
      brave_vpn::prefs::kBraveVPNShowButton,
      base::BindRepeating(&BraveBrowserView::OnPreferenceChanged,
                          base::Unretained(this)));
#endif

  // Only normal window (tabbed) should have sidebar.
  const bool can_have_sidebar = sidebar::CanUseSidebar(browser_);
  if (can_have_sidebar) {
    std::optional<size_t> sidebar_index;
    if (tabs::IsUpstreamVerticalTabsForceEnabled() &&
        vertical_tab_strip_region_view_) {
      // As vertical tab strip could be drawn over atop the sidebar, we need to
      // make sidebar the prior to the vertical tab strip for z-ordering.

      auto vertical_tab_strip_region_view_index =
          GetIndexOf(vertical_tab_strip_region_view_);
      CHECK(vertical_tab_strip_region_view_index);
      sidebar_index = *vertical_tab_strip_region_view_index;
    }

    // Unretained() is safe: `this` owns `sidebar_container_view_` (added via
    // AddChildView), so the container cannot outlive the callback target.
    sidebar_container_view_ = AddChildViewAt(
        std::make_unique<SidebarContainerView>(
            browser_,
            base::BindRepeating(
                &BraveBrowserView::OnSidebarControlViewVisibilityChanged,
                base::Unretained(this))),
        sidebar_index.value_or(children().size()));

    side_panel_->SetResizeArea(
        std::make_unique<views::BraveSidePanelResizeArea>(side_panel_));

#if defined(USE_AURA)
    sidebar_host_view_ =
        AddChildViewAt(std::make_unique<views::View>(),
                       sidebar_index.value_or(children().size()));
#endif

    pref_change_registrar_.Add(
        prefs::kSidePanelHorizontalAlignment,
        base::BindRepeating(&BraveBrowserView::OnPreferenceChanged,
                            base::Unretained(this)));

    sidebar::SidebarController::From(browser_)->SetSidebar(
        *sidebar_container_view_);

    UpdateSideBarHorizontalAlignment();
  }

  const bool supports_vertical_tabs =
      VerticalTabController::From(browser_)->SupportsBraveVerticalTabs();
  if (supports_vertical_tabs) {
    vertical_tab_strip_host_view_ =
        AddChildView(std::make_unique<views::View>());
    vertical_tab_strip_host_view_->SetBackground(
        views::CreateSolidBackground(kColorToolbar));
  }

  if (BrowserSupportsFocusMode(browser_)) {
    auto* controller = FocusModeController::From(browser_);
    CHECK(controller);
    focus_mode_observation_.Observe(controller);

    if (features::kFocusModeUrlDisplay.Get() ==
        features::FocusModeUrlDisplay::kTitleBar) {
      focus_mode_title_bar_view_ =
          AddChildView(std::make_unique<FocusModeTitleBarView>());
      focus_mode_title_bar_view_->SetVisible(false);
    }

    focus_mode_top_overlay_ =
        AddChildView(std::make_unique<FocusModeTopOverlay>(
            base::PassKey<BraveBrowserView>(), this));
  }

  EnsureFindBarHostViewIsLastChild();
}

void BraveBrowserView::EnsureFindBarHostViewIsLastChild() {
  CHECK(find_bar_host_view_);

  // FindBarHost uses this view as kHostViewKey. See
  // BrowserView::find_bar_host_view().
  ReorderChildView(find_bar_host_view_, -1);
}

void BraveBrowserView::OnCompactModePrefChanged() {
  InvalidateLayout();
}

void BraveBrowserView::OnPreferenceChanged(const std::string& pref_name) {
  if (pref_name == brave_tabs::kVerticalTabsEnabled) {
    UpdateTabSearchBubbleHost();
    return;
  }

  if (pref_name == kWebViewRoundedCorners) {
    UpdateRoundedCornersUI();
    return;
  }

  if (pref_name == prefs::kSidePanelHorizontalAlignment) {
    UpdateSideBarHorizontalAlignment();
    return;
  }

#if BUILDFLAG(ENABLE_BRAVE_VPN)
  if (pref_name == brave_vpn::prefs::kBraveVPNShowButton) {
    vpn_panel_controller_.ResetBubbleManager();
    return;
  }
#endif
}

void BraveBrowserView::UpdateSideBarHorizontalAlignment() {
  DCHECK(sidebar_container_view_);

  const bool on_left = !GetProfile()->GetPrefs()->GetBoolean(
      prefs::kSidePanelHorizontalAlignment);

  // Panel has different border per horizontal alignment.
  side_panel_->UpdateBorder();

  sidebar_container_view_->SetSidebarOnLeft(on_left);

  if (base::FeatureList::IsEnabled(sidebar::features::kSidebarWebPanel)) {
    GetBraveMultiContentsView()->SetWebPanelOnLeft(on_left);
  }

  DeprecatedLayoutImmediately();
}

BraveBrowserView::~BraveBrowserView() {
  tab_cycling_event_handler_.reset();

  // Destroying delegate view to clear vertical tab state. See its dtor.
  if (vertical_tab_strip_container_view_) {
    auto container_view = RemoveChildViewT(vertical_tab_strip_container_view_);
    vertical_tab_strip_container_view_ = nullptr;
  }
}

void BraveBrowserView::ShowBraveVPNBubble(bool show_select) {
#if BUILDFLAG(ENABLE_BRAVE_VPN)
  vpn_panel_controller_.ShowBraveVPNPanel(show_select);
#endif
}

views::View* BraveBrowserView::GetAnchorViewForBraveVPNPanel() {
#if BUILDFLAG(ENABLE_BRAVE_VPN)
  auto* vpn_button =
      static_cast<BraveToolbarView*>(toolbar())->brave_vpn_button();
  if (vpn_button->GetVisible()) {
    return vpn_button;
  }
  return toolbar()->app_menu_button();
#else
  return nullptr;
#endif
}

gfx::Rect BraveBrowserView::GetShieldsBubbleRect() {
  if (web_app::AppBrowserController::IsWebApp(browser())) {
    if (page_info::features::IsShowBraveShieldsInPageInfoEnabled()) {
      // No PWA title-bar Shields anchor; the Page Info surface owns Shields, so
      // we do not add a second Shields toolbar button or bubble anchor here.
      return gfx::Rect();
    }

#if BUILDFLAG(ENABLE_EXTENSIONS)
    if (BraveShieldsToolbarButton* pwa = GetPwaShieldsToolbarButton()) {
      if (views::Widget* bubble = pwa->GetBubbleWidget()) {
        return bubble->GetClientAreaBoundsInScreen();
      }
    }
#endif

    // PWA window without a visible title-bar Shields control (e.g. bubble not
    // created yet, or install path did not add the button).
    return gfx::Rect();
  }

  auto* brave_location_bar_view =
      static_cast<BraveLocationBarView*>(GetLocationBarView());
  if (!brave_location_bar_view) {
    return gfx::Rect();
  }

  auto* shields_action_view =
      brave_location_bar_view->brave_actions_contatiner_view()
          ->GetShieldsActionView();
  if (!shields_action_view) {
    return gfx::Rect();
  }

  auto* bubble_widget = shields_action_view->GetBubbleWidget();
  if (!bubble_widget) {
    return gfx::Rect();
  }

  return bubble_widget->GetClientAreaBoundsInScreen();
}

bool BraveBrowserView::GetTabStripVisible() const {
  if (auto* vtc = VerticalTabController::From(browser());
      vtc->ShouldShowBraveVerticalTabs()) {
    return false;
  }

  return BrowserView::GetTabStripVisible();
}

void BraveBrowserView::SetStarredState(bool is_starred) {
  BraveBookmarkButton* button =
      static_cast<BraveToolbarView*>(toolbar())->bookmark_button();
  if (button) {
    button->SetToggled(is_starred);
  }
}

void BraveBrowserView::URLStarredChanged(content::WebContents* web_contents,
                                         bool starred,
                                         bool is_bookmark_added_or_removed) {
  if (web_contents == GetActiveWebContents()) {
    SetStarredState(starred);
  }
}

void BraveBrowserView::ObserveBookmarkTabHelper(
    content::WebContents* contents) {
  bookmark_tab_helper_observation_.Reset();
  if (auto* bookmark_helper =
          contents ? BookmarkTabHelper::FromWebContents(contents) : nullptr) {
    bookmark_tab_helper_observation_.Observe(bookmark_helper);
    SetStarredState(bookmark_helper->is_starred());
  } else {
    SetStarredState(false);
  }
}

void BraveBrowserView::OnActiveTabWillDiscardContents(
    tabs::TabInterface* tab,
    content::WebContents* old_contents,
    content::WebContents* new_contents) {
  ObserveBookmarkTabHelper(new_contents);
}

void BraveBrowserView::OnActiveTabWillDetach(
    tabs::TabInterface* tab,
    tabs::TabInterface::DetachReason reason) {
  bookmark_tab_helper_observation_.Reset();
}

#if BUILDFLAG(ENABLE_SPEEDREADER)
ReaderModeToolbarView* BraveBrowserView::reader_mode_toolbar() {
  return BraveContentsContainerView::From(
             GetBraveMultiContentsView()->GetActiveContentsContainerView())
      ->reader_mode_toolbar();
}

speedreader::SpeedreaderBubbleView* BraveBrowserView::ShowSpeedreaderBubble(
    speedreader::SpeedreaderTabHelper* tab_helper,
    speedreader::SpeedreaderBubbleLocation location) {
  views::View* anchor = nullptr;
  views::BubbleBorder::Arrow arrow = views::BubbleBorder::NONE;
  switch (location) {
    case speedreader::SpeedreaderBubbleLocation::kLocationBar:
      anchor = GetLocationBarView();
      arrow = views::BubbleBorder::TOP_RIGHT;
      break;
    case speedreader::SpeedreaderBubbleLocation::kToolbar:
      anchor = reader_mode_toolbar()->toolbar();
      arrow = views::BubbleBorder::TOP_LEFT;
      break;
  }

  auto* reader_mode_bubble =
      new speedreader::ReaderModeBubble(anchor, tab_helper);
  views::BubbleDialogDelegateView::CreateBubble(reader_mode_bubble);
  reader_mode_bubble->SetArrow(arrow);
  reader_mode_bubble->Show();
  return reader_mode_bubble;
}

void BraveBrowserView::UpdateReaderModeToolbar() {
  auto is_distilled = [](content::WebContents* web_contents) {
    if (!web_contents) {
      return false;
    }
    if (auto* th = speedreader::SpeedreaderTabHelper::From(
            tabs::TabInterface::MaybeGetFromContents(web_contents))) {
      return speedreader::IsDistilled(th->PageDistillState());
    }
    return false;
  };
  reader_mode_toolbar()->SetVisible(
      is_distilled(browser()->tab_strip_model()->GetActiveWebContents()));

  // Need to update inactive split tabs' reader mode toolbar because
  // it's also visible.
  auto* contents_container = BraveContentsContainerView::From(
      GetBraveMultiContentsView()->GetInactiveContentsContainerView());
  auto* reader_mode_toolbar = contents_container->reader_mode_toolbar();
  reader_mode_toolbar->SetVisible(
      is_distilled(contents_container->contents_view()->web_contents()));
}
#endif  // BUILDFLAG(ENABLE_SPEEDREADER)

gfx::Rect BraveBrowserView::GetBoundingBoxInScreenForMouseOverHandling() const {
  gfx::Rect browser_bounds = GetBoundsInScreen();
  gfx::Rect top_container_bounds = top_container_->GetBoundsInScreen();
  int top = top_container_bounds.bottom();
  return gfx::Rect(browser_bounds.x(), top, browser_bounds.width(),
                   browser_bounds.bottom() - top);
}

std::optional<int> BraveBrowserView::GetVerticalTabStripWidthAtWindowEdge()
    const {
  if (!vertical_tab_strip_host_view_ || !vertical_tab_strip_container_view_ ||
      !VerticalTabController::From(browser())->ShouldShowBraveVerticalTabs()) {
    return std::nullopt;
  }

  // The host view's preferred size comes from the region view's minimum size,
  // which is zero while the strip overlaps the contents.
  if (vertical_tab_strip_host_view_->GetPreferredSize().width() == 0) {
    return std::nullopt;
  }

  // While floating, the strip keeps the width it occupies at rest but draws
  // over the contents next to it.
  if (vertical_tab_strip_container_view_->vertical_tab_strip_region_view()
          ->state() == BraveVerticalTabStripRegionView::State::kFloating) {
    return std::nullopt;
  }

  // The rendered width rather than the occupied one: with rounded contents the
  // strip draws a few pixels past the width the layout insets them by.
  return vertical_tab_strip_container_view_->width();
}

bool BraveBrowserView::HasSelectedURL() const {
  if (!GetLocationBarView() || !GetLocationBarView()->HasFocus()) {
    return false;
  }
  auto* brave_omnibox_view =
      static_cast<BraveOmniboxViewViews*>(GetLocationBarView()->omnibox_view());
  return brave_omnibox_view && brave_omnibox_view->SelectedTextIsURL();
}

void BraveBrowserView::CleanAndCopySelectedURL() {
  if (!GetLocationBarView()) {
    return;
  }
  auto* brave_omnibox_view =
      static_cast<BraveOmniboxViewViews*>(GetLocationBarView()->omnibox_view());
  if (!brave_omnibox_view) {
    return;
  }
  brave_omnibox_view->CleanAndCopySelectedURL();
}

void BraveBrowserView::OnAcceleratorsChanged(
    const commands::AcceleratorPrefManager::Accelerators& changed) {
  DCHECK(base::FeatureList::IsEnabled(commands::features::kBraveCommands));

  auto* focus_manager = GetFocusManager();
  DCHECK(focus_manager);

  for (const auto& [command_id, accelerators] : changed) {
    if (IsUnsupportedCommand(command_id, browser())) {
      continue;
    }

    std::vector<ui::Accelerator> old_accelerators;
    for (const auto& [accelerator, accelerator_command] : accelerator_table_) {
      if (accelerator_command != command_id) {
        continue;
      }
      old_accelerators.push_back(accelerator);
    }

    // Register current accelerators
    for (const auto& accelerator : accelerators) {
      if (focus_manager->IsAcceleratorRegistered(accelerator, this)) {
        focus_manager->UnregisterAccelerator(accelerator, this);
      }

      focus_manager->RegisterAccelerator(
          accelerator, ui::AcceleratorManager::kNormalPriority, this);
      accelerator_table_[accelerator] = command_id;
    }

    // Unregister removed accelerators
    for (const auto& old_accelerator : old_accelerators) {
      if (std::ranges::contains(accelerators, old_accelerator)) {
        continue;
      }
      focus_manager->UnregisterAccelerator(old_accelerator, this);
      accelerator_table_.erase(old_accelerator);
    }
  }
}

void BraveBrowserView::OnFocusModeToggled(bool enabled) {
  UpdateFocusModeState();
}

// Raven release check begin
#if BUILDFLAG(IS_WIN)
namespace {

constexpr char kRavenReleaseStatus[] = "raven.releases.status";
constexpr char kRavenSkippedVersion[] = "raven.releases.skipped_version";
// 1.101.64 only checks /latest with the original public key. Keep 1.101.65
// there for late upgrades. Newer clients check recent releases independently
// of GitHub's Latest badge. No release can supply an alternative public key.
constexpr char kRavenReleaseList[] =
    "https://api.github.com/repos/nothoov/Raven/releases?per_page=10";

// UI sequence only. The request and notice are shared across all normal
// windows. Neither remote metadata nor preferences ever supply an arbitrary URL.
struct RavenReleaseSession {
  bool queued = false;
  bool started = false;
  bool shown = false;
  bool waiting_for_network = false;
  unsigned retries = 0;
  base::OneShotTimer next_check;
  std::string failed_version;
  std::string version;
  std::string phase;
  std::string hash;
  int size = 0;
  std::unique_ptr<network::SimpleURLLoader> loader;
};

RavenReleaseSession& RavenRelease() {
  static base::NoDestructor<RavenReleaseSession> session;
  return *session;
}

std::string RavenSetupName(const std::string& version) {
  return "Raven-" + version + "-Setup-x64.exe";
}

std::string RavenSetupURL(const std::string& version) {
  return "https://github.com/nothoov/Raven/releases/download/v" + version +
         "/" + RavenSetupName(version);
}

// Only a canonical stable vMAJOR.MINOR.PATCH release with a published Windows
// installer qualifies. Equality is literal before GURL can normalize the path.
std::optional<std::string> RavenPublishedVersion(const base::DictValue& data) {
  const auto* tag = data.FindString("tag_name");
  const auto* page = data.FindString("html_url");
  const auto* assets = data.FindList("assets");
  if (!tag || !tag->starts_with('v') || tag->size() > 33 || !page || !assets ||
      data.FindBool("draft").value_or(true) ||
      data.FindBool("prerelease").value_or(true) ||
      *page != "https://github.com/nothoov/Raven/releases/tag/" + *tag) {
    return std::nullopt;
  }
  const std::string version = tag->substr(1);
  const base::Version parsed(version);
  if (!parsed.IsValid() || parsed.components().size() != 3 ||
      parsed.GetString() != version) {
    return std::nullopt;
  }
  for (const auto& entry : *assets) {
    const auto* asset = entry.GetIfDict();
    if (!asset) {
      continue;
    }
    const auto* name = asset->FindString("name");
    const auto* url = asset->FindString("browser_download_url");
    const auto* state = asset->FindString("state");
    if (name && *name == RavenSetupName(version) &&
        url && *url == RavenSetupURL(version) && state && *state == "uploaded" &&
        asset->FindInt("size").value_or(0) > 0) {
      return version;
    }
  }
  return std::nullopt;
}

bool RavenRegularWindow(BrowserWindowInterface* browser) {
  return browser && !browser_shutdown::IsTryingToQuit() &&
         !browser_shutdown::HasShutdownStarted() && !browser->IsDeleteScheduled() &&
         browser->GetType() == BrowserWindowInterface::Type::TYPE_NORMAL &&
         browser->GetProfile()->IsRegularProfile() &&
         !browser->GetProfile()->IsOffTheRecord() &&
         !browser->GetProfile()->IsGuestSession();
}

// Re-evaluate the current windows when a timer fires. Never keep a profile
// alive to service a timer or check from a private-only process.
bool RavenCanCheck() {
  if (!g_browser_process || browser_shutdown::HasShutdownStarted() ||
      browser_shutdown::IsTryingToQuit())
    return false;
  const auto* cmd = base::CommandLine::ForCurrentProcess();
  if (cmd->HasSwitch("disable-background-networking") || cmd->HasSwitch("headless"))
    return false;
  bool found = false;
  GlobalBrowserCollection::GetInstance()->ForEach(
      [&found](BrowserWindowInterface* browser) {
        found = RavenRegularWindow(browser);
        return !found;
      });
  return found;
}

void RavenFetchRelease();

// Only a failed network check needs a reconnect observer. The session
// outlives all windows. Remove the observer before retrying the request.
class RavenReconnectObserver final
    : public net::NetworkChangeNotifier::NetworkChangeObserver {
 public:
  void OnNetworkChanged(net::NetworkChangeNotifier::ConnectionType type) override {
    auto& s = RavenRelease();
    if (type == net::NetworkChangeNotifier::CONNECTION_NONE ||
        !s.waiting_for_network || s.queued || s.loader || !RavenCanCheck())
      return;
    s.queued = true;
    s.next_check.Start(FROM_HERE, base::Seconds(2),
                       base::BindOnce(&RavenFetchRelease));
  }
};

void RavenWatchNetwork(bool watch) {
  auto& s = RavenRelease();
  if (s.waiting_for_network == watch)
    return;
  static base::NoDestructor<RavenReconnectObserver> observer;
  if (watch)
    net::NetworkChangeNotifier::AddNetworkChangeObserver(observer.get());
  else
    net::NetworkChangeNotifier::RemoveNetworkChangeObserver(observer.get());
  s.waiting_for_network = watch;
}

// This timer is shared by all windows. A reconnect can accelerate a pending
// retry, but never adds an attempt. Do not repeat an installer failure.
void RavenScheduleCheck(bool network_error) {
  auto& s = RavenRelease();
  base::TimeDelta delay = base::Hours(6);
  constexpr std::array<base::TimeDelta, 3> delays = {
      base::Seconds(30), base::Minutes(2), base::Minutes(10)};
  if (network_error && s.retries < delays.size()) {
    delay = delays[s.retries++];
    RavenWatchNetwork(true);
  } else {
    s.retries = 0;
    RavenWatchNetwork(false);
  }
  s.next_check.Start(FROM_HERE, delay, base::BindOnce(&RavenFetchRelease));
}

void RavenCheckComplete(const char* phase, bool network_error = false) {
  RavenRelease().phase = phase;
  g_browser_process->local_state()->SetString(kRavenReleaseStatus, phase);
  RavenScheduleCheck(network_error);
}

// Signed user-level updates. Network and preference state is UI-only. Registry
// probes, file hashing, and waiting for Setup run exclusively on worker threads.
enum class RavenInstallState { kCurrent, kStaged, kUnsupported };

RavenInstallState RavenInstalledCopy(const std::string& version) {
  installer::ProductState state;
  base::FilePath self;
  if (!state.Initialize(false) || state.is_msi() ||
      !base::PathService::Get(base::FILE_EXE, &self) ||
      !base::FilePath::CompareEqualIgnoreCase(self.BaseName().value(), L"raven.exe")) {
    return RavenInstallState::kUnsupported;
  }
  // Only update the registered per-user application (including a custom
  // destination). Never update another installation from a portable copy.
  const auto setup = state.GetSetupPath();
  const auto expected = self.DirName().AppendASCII(state.version().GetString())
      .Append(installer::kInstallerDir).Append(installer::kSetupExe);
  if (setup.empty() || !base::PathExists(setup) ||
      !base::FilePath::CompareEqualIgnoreCase(
          setup.value(), expected.value())) {
    return RavenInstallState::kUnsupported;
  }
  if (state.version() == version_info::GetVersion()) {
    return RavenInstallState::kCurrent;
  }
  const auto& fields = state.version().components();
  installer::AppCommand rename(installer::kCmdRenameChromeExe, {});
  if (!state.commands().Get(installer::kCmdRenameChromeExe, &rename))
    return RavenInstallState::kUnsupported;
  const auto cmd = base::CommandLine::FromString(rename.command_line());
  if (fields.size() == 4 && state.version() > version_info::GetVersion() &&
      state.old_version() && *state.old_version() == version_info::GetVersion() &&
      base::FilePath::CompareEqualIgnoreCase(cmd.GetProgram().value(), expected.value()) &&
      cmd.HasSwitch(installer::switches::kRenameChromeExe) &&
      base::PathExists(self.DirName().Append(installer::kChromeNewExe)) &&
      base::PathExists(self.DirName().Append(installer::kChromeProxyNewExe)) &&
      state.version().GetString() == base::NumberToString(fields.front()) + "." + version) {
    return RavenInstallState::kStaged;
  }
  return RavenInstallState::kUnsupported;
}

bool RavenInstallVerified(base::FilePath temporary, std::string version,
                          int bytes, std::string hash) {
  base::ScopedTempDir directory;
  if (!directory.CreateUniqueTempDir()) {
    base::DeleteFile(temporary);
    return false;
  }
  const auto setup = directory.GetPath().AppendASCII(RavenSetupName(version));
  if (!base::Move(temporary, setup)) {
    base::DeleteFile(temporary);
    return false;
  }
  // Deny writes, renames and replacement from the moment we hash the
  // installer until the process exits. Never launch a URL or a shell.
  base::File locked(setup, base::File::FLAG_OPEN | base::File::FLAG_READ |
                           base::File::FLAG_WIN_EXCLUSIVE_WRITE |
                           base::File::FLAG_WIN_SEQUENTIAL_SCAN);
  std::array<uint8_t, 32> digest;
  if (!locked.IsValid() || locked.GetLength() != bytes ||
      !crypto::hash::HashFile(crypto::hash::kSha256, &locked, digest) ||
      base::HexEncodeLower(digest) != hash ||
      RavenInstalledCopy(version) != RavenInstallState::kCurrent) {
    return false;
  }
  base::CommandLine install(setup);
  install.AppendSwitch("silent");
  base::LaunchOptions options;
  options.current_directory = directory.GetPath();
  options.environment[L"RavenSoftwareUpdateIsMachine"] = L"";
  auto child = base::LaunchProcess(install, options);
  int code = -1;
  return child.IsValid() && child.WaitForExitWithTimeout(base::Minutes(12), &code) &&
         code == 0 && RavenInstalledCopy(version) == RavenInstallState::kStaged;
}

void RavenUpdateStatus(const char* phase) {
  if (!g_browser_process || browser_shutdown::HasShutdownStarted())
    return;
  auto& s = RavenRelease();
  s.phase = phase;
  if (s.phase == "failed")
    s.failed_version = s.version;
  g_browser_process->local_state()->SetString(kRavenReleaseStatus,
      s.phase == "manual" ? s.version : s.phase + ":" + s.version);
  if (s.phase == "manual" || s.phase == "skipped" || s.phase == "failed")
    RavenScheduleCheck(false);
}

void RavenOfferRelease(BrowserWindowInterface* browser);

void RavenUpdateReady(bool ok) {
  if (!g_browser_process || browser_shutdown::HasShutdownStarted())
    return;
  RavenUpdateStatus(ok ? "ready" : "failed");
  if (ok)
    RavenOfferRelease(GlobalBrowserCollection::GetInstance()->GetLastActiveBrowser());
}

bool RavenAssetHost(const GURL& url) {
  return url.SchemeIs("https") && !url.has_username() && !url.has_password() &&
         url.EffectiveIntPort() == 443 && url.host() == "release-assets.githubusercontent.com";
}

void RavenSetupDownloaded(base::FilePath path) {
  auto& s = RavenRelease();
  auto loader = std::move(s.loader);
  if (path.empty() || !loader || loader->NetError() != net::OK ||
      !loader->ResponseInfo() || !loader->ResponseInfo()->headers ||
      loader->ResponseInfo()->headers->response_code() != 200 ||
      !(RavenAssetHost(loader->GetFinalURL()) ||
        loader->GetFinalURL() == GURL(RavenSetupURL(s.version))) ||
      browser_shutdown::HasShutdownStarted() || !g_browser_process) {
    if (!path.empty()) {
      base::ThreadPool::PostTask(FROM_HERE, {base::MayBlock()},
          base::BindOnce([](base::FilePath p) { base::DeleteFile(p); }, path));
    }
    RavenUpdateStatus("failed");
    return;
  }
  RavenUpdateStatus("installing");
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_VISIBLE,
                  base::TaskShutdownBehavior::CONTINUE_ON_SHUTDOWN},
      base::BindOnce(&RavenInstallVerified, path, s.version, s.size, s.hash),
      base::BindOnce(&RavenUpdateReady));
}

void RavenDownloadSetup(RavenInstallState installed) {
  if (browser_shutdown::HasShutdownStarted() || !g_browser_process)
    return;
  auto& s = RavenRelease();
  if (installed == RavenInstallState::kStaged) {
    RavenUpdateReady(true);
    return;
  }
  if (installed != RavenInstallState::kCurrent) {
    RavenUpdateStatus("manual");
    return;
  }
  if (g_browser_process->local_state()->GetString(kRavenSkippedVersion) == s.version) {
    RavenUpdateStatus("skipped");
    return;
  }
  auto factory = g_browser_process->shared_url_loader_factory();
  if (!factory || s.loader || s.size <= 0 || s.hash.empty()) {
    RavenUpdateStatus("failed");
    return;
  }
  constexpr auto annotation = net::DefineNetworkTrafficAnnotation(
      "raven_signed_update", R"(
        semantics {
          sender: "Raven browser updates"
          description: "Download a signed Raven release from GitHub for installation."
          trigger: "A newer stable signed build is available on startup."
          data: "Public setup name only. No cookies or browsing data."
          destination: OTHER
          destination_other: "GitHub release assets"
        }
        policy {
          cookies_allowed: NO
          setting: "Skip the update in About Raven or disable background networking."
          policy_exception_justification: "Only registered personal installations."
        })");
  auto request = std::make_unique<network::ResourceRequest>();
  request->url = GURL(RavenSetupURL(s.version));
  request->credentials_mode = network::mojom::CredentialsMode::kOmit;
  request->load_flags = net::LOAD_DISABLE_CACHE;
  s.loader = network::SimpleURLLoader::Create(std::move(request), annotation);
  s.loader->SetOnRedirectCallback(base::BindRepeating(
      [](const GURL&, const net::RedirectInfo& redirect,
         const network::mojom::URLResponseHead&, std::vector<std::string>*) {
        if (!RavenAssetHost(redirect.new_url)) {
          RavenRelease().loader.reset();
          RavenUpdateStatus("failed");
        }
      }));
  s.loader->SetTimeoutDuration(base::Minutes(30));
  RavenUpdateStatus("downloading");
  s.loader->DownloadToTempFile(factory.get(), base::BindOnce(&RavenSetupDownloaded), s.size);
}

void RavenPrepareUpdate() {
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_VISIBLE},
      base::BindOnce(&RavenInstalledCopy, RavenRelease().version),
      base::BindOnce(&RavenDownloadSetup));
}

// The release document may control neither the command line nor a path.
// Its GitHub digest is authenticated by the Raven publisher key.
bool RavenReadSignedAsset(const base::DictValue& data, const std::string& version) {
  const auto* body = data.FindString("body");
  const auto* assets = data.FindList("assets");
  if (!body || !assets)
    return false;
  for (const auto& entry : *assets) {
    const auto* asset = entry.GetIfDict();
    if (!asset)
      continue;
    const auto* name = asset->FindString("name");
    const auto* url = asset->FindString("browser_download_url");
    const auto* sha = asset->FindString("digest");
    const auto* state = asset->FindString("state");
    const int size = asset->FindInt("size").value_or(0);
    if (name && *name == RavenSetupName(version) && url && *url == RavenSetupURL(version) &&
        state && *state == "uploaded" && size > 0 && size <= 768 * 1024 * 1024 &&
        sha && sha->starts_with("sha256:") &&
        RavenVerifyUpdateSignature(version, size, sha->substr(7), *body)) {
      RavenRelease().hash = sha->substr(7);
      RavenRelease().size = size;
      return true;
    }
  }
  return false;
}

void RavenOfferRelease(BrowserWindowInterface* browser) {
  auto& session = RavenRelease();
  if (session.phase != "ready" || session.shown || session.version.empty() || !RavenRegularWindow(browser) ||
      g_browser_process->local_state()->GetString(kRavenSkippedVersion) ==
          session.version) {
    return;
  }
  auto* view = BraveBrowserView::GetBrowserViewForBrowser(browser);
  auto* widget = view ? view->GetWidget() : nullptr;
  if (!widget || widget->IsClosed() || !widget->IsVisible() ||
      !widget->IsActive() || widget->IsFullscreen()) {
    return;
  }
  session.shown = true;
  const auto local = [](const char16_t* en, const char16_t* de,
                        const char16_t* es, const char16_t* fr,
                        const char16_t* ar) {
    const auto& locale = g_browser_process->GetApplicationLocale();
    if (locale.starts_with("de")) return de;
    if (locale.starts_with("es")) return es;
    if (locale.starts_with("fr")) return fr;
    if (locale.starts_with("ar")) return ar;
    return en;
  };
  auto model = ui::DialogModel::Builder()
      .SetIcon(ui::ImageModel::FromImageSkia(
          gfx::CreateVectorIcon(kAppMenuColorIcon, 32, 0xffc1afff)))
      .SetTitle(u"Raven " + base::ASCIIToUTF16(session.version) +
                local(u" is ready", u" ist bereit", u" está listo",
                      u" est prêt", u" جاهز"))
      .AddParagraph(ui::DialogModelLabel(
          local(u"Restart to finish updating, or keep browsing and Raven will finish the next time you open it.",
                u"Starte Raven jetzt neu oder surfe weiter. Das Update wird beim nächsten Start abgeschlossen.",
                u"Reinicia ahora o sigue navegando. Raven terminará la actualización la próxima vez que lo abras.",
                u"Redémarrez maintenant ou continuez à naviguer. Raven terminera la mise à jour au prochain démarrage.",
                u"أعد التشغيل الآن أو تابع التصفح. سيكمل Raven التحديث في المرة التالية التي تفتحه فيها.")))
      .AddOkButton(
          base::BindOnce([](base::WeakPtr<BrowserWindowInterface> window) {
            if (RavenRegularWindow(window.get()) && RavenRelease().phase == "ready")
              chrome::AttemptRelaunch();
          }, browser->GetWeakPtr()),
          ui::DialogModel::Button::Params().SetLabel(local(
              u"Restart now", u"Jetzt neu starten", u"Reiniciar ahora",
              u"Redémarrer", u"إعادة التشغيل الآن")))
      .AddCancelButton(base::DoNothing(),
          ui::DialogModel::Button::Params().SetLabel(local(
              u"Later", u"Später", u"Más tarde", u"Plus tard", u"لاحقًا")))
      .SetCloseActionCallback(base::DoNothing())
      .DisableCloseOnDeactivate()
      .OverrideDefaultButton(ui::mojom::DialogButton::kNone)
      .Build();
  constrained_window::ShowBrowserModal(std::move(model), widget->GetNativeWindow());
}

void RavenReleaseResponse(std::optional<std::string> body) {
  auto& session = RavenRelease();
  auto loader = std::move(session.loader);
  if (browser_shutdown::HasShutdownStarted() || !g_browser_process) {
    return;
  }
  const auto* response = loader->ResponseInfo();
  if (!body || loader->NetError() != net::OK || !response || !response->headers ||
      response->headers->response_code() != 200 ||
      loader->GetFinalURL() != GURL(kRavenReleaseList)) {
    // Respect rate limiting and HTTP denials. Short retries are for
    // transport failures, e.g. startup before Wi-Fi has connected.
    RavenCheckComplete("unavailable", loader->NetError() != net::OK &&
        (!response || !response->headers));
    return;
  }
  auto releases = base::JSONReader::ReadList(*body, base::JSON_PARSE_RFC, 32);
  const base::DictValue* data = nullptr;
  std::optional<std::string> version;
  // GitHub publication order can differ from numeric version order. Choose
  // the highest stable candidate, then authenticate that exact entry. A bad
  // signature must not select another release or start an installer download.
  if (releases) {
    for (const auto& entry : *releases) {
      const auto* release = entry.GetIfDict();
      if (!release) {
        continue;
      }
      const auto candidate = RavenPublishedVersion(*release);
      if (candidate &&
          (!version || base::Version(*candidate) > base::Version(*version))) {
        data = release;
        version = candidate;
      }
    }
  }
  const base::Version installed(
      version_info::GetBraveVersionWithoutChromiumMajorVersion());
  if (!data || !version || !installed.IsValid() || installed.components().size() != 3) {
    RavenCheckComplete("unavailable");
    return;
  }
  if (base::Version(*version) <= installed) {
    RavenCheckComplete("current");
    return;
  }
  if (!RavenReadSignedAsset(*data, *version)) {
    RavenCheckComplete("unverified");
    return;
  }
  // A scheduled poll must not relaunch a failed installer indefinitely.
  // Keep offering the explicit Retry button for that same signed version.
  const bool failed_same_version = session.failed_version == *version;
  session.version = *version;
  if (failed_same_version) {
    RavenUpdateStatus("failed");
    return;
  }
  RavenUpdateStatus("preparing");
  RavenPrepareUpdate();
}

void RavenFetchRelease() {
  auto& session = RavenRelease();
  session.next_check.Stop();
  RavenWatchNetwork(false);
  session.queued = false;
  if (session.loader || session.phase == "preparing" || session.phase == "installing" ||
      session.phase == "downloading" || session.phase == "ready") {
    return;
  }
  if (!RavenCanCheck()) {
    session.started = false;
    return;
  }
  session.started = true;
  g_browser_process->local_state()->SetString(kRavenReleaseStatus, "checking");
  auto factory = g_browser_process->shared_url_loader_factory();
  if (!factory) {
    RavenCheckComplete("unavailable", true);
    return;
  }
  constexpr auto annotation = net::DefineNetworkTrafficAnnotation(
      "raven_public_release_check", R"(
        semantics {
          sender: "Raven release checker"
          description: "Check recent public Raven releases on GitHub for a signed update."
          trigger: "At startup, periodically, after a network failure or by "
                   "user request, only with a regular browser window."
          data: "Fixed public URL. No profile identifiers or browsing data."
          destination: OTHER
          destination_other: "GitHub"
        }
        policy {
          cookies_allowed: NO
          setting: "Disabled when background networking is disabled."
          policy_exception_justification: "No browser policy for public release checks."
        })");
  auto request = std::make_unique<network::ResourceRequest>();
  request->url = GURL(kRavenReleaseList);
  request->credentials_mode = network::mojom::CredentialsMode::kOmit;
  request->redirect_mode = network::mojom::RedirectMode::kError;
  request->load_flags = net::LOAD_DISABLE_CACHE;
  request->headers.SetHeader("Accept", "application/vnd.github+json");
  session.loader = network::SimpleURLLoader::Create(std::move(request), annotation);
  session.loader->SetTimeoutDuration(base::Seconds(10));
  session.loader->DownloadToString(factory.get(), base::BindOnce(&RavenReleaseResponse),
                                   2 * 1024 * 1024);
}

void RavenCheckOnce(BrowserWindowInterface* browser) {
  if (!RavenRegularWindow(browser)) {
    return;
  }
  auto& session = RavenRelease();
  if (session.started) {
    RavenOfferRelease(browser);
    return;
  }
  if (session.queued) {
    return;
  }
  const auto* cmd = base::CommandLine::ForCurrentProcess();
  if (cmd->HasSwitch("disable-background-networking") || cmd->HasSwitch("headless")) {
    session.started = true;
    g_browser_process->local_state()->SetString(kRavenReleaseStatus, "disabled");
    return;
  }
  session.queued = true;
  g_browser_process->local_state()->SetString(kRavenReleaseStatus, "checking");
  session.next_check.Start(FROM_HERE, base::Seconds(2),
                           base::BindOnce(&RavenFetchRelease));
}
}  // namespace

// Only the trusted About page can request an action, and WebUI requires
// a recent user gesture. The page cannot pass a URL, version or command line.
void RavenHandleUpdateAction(const std::string& action) {
  auto& s = RavenRelease();
  if (!RavenCanCheck())
    return;
  if (action == "check") {
    if (!s.loader && !s.queued) {
      s.retries = 0;
      RavenFetchRelease();
    }
    return;
  }
  if (s.version.empty())
    return;
  auto* prefs = g_browser_process->local_state();
  if (action == "skip" && s.phase == "downloading") {
    s.loader.reset();
    prefs->SetString(kRavenSkippedVersion, s.version);
    RavenUpdateStatus("skipped");
  } else if (action == "resume" && !s.loader && !s.queued &&
             (s.phase == "skipped" || s.phase == "failed")) {
    s.next_check.Stop();
    s.failed_version.clear();
    prefs->ClearPref(kRavenSkippedVersion);
    RavenUpdateStatus("preparing");
    RavenPrepareUpdate();
  } else if (action == "restart" && s.phase == "ready") {
    chrome::AttemptRelaunch();
  }
}
#endif
// Raven release check end

void BraveBrowserView::AddedToWidget() {
  BrowserView::AddedToWidget();
#if BUILDFLAG(IS_WIN)
  RavenCheckOnce(browser());
#endif

  browser_window_mouse_event_handler_ =
      std::make_unique<BrowserWindowMouseEventHandler>(this);

  // we must call all new views once BraveBrowserView is added to widget
  GetBrowserViewLayout()->set_sidebar_container(sidebar_container_view_);

  if (vertical_tab_strip_host_view_) {
    vertical_tab_strip_container_view_ =
        AddChildView(std::make_unique<BraveVerticalTabStripContainerView>(
            this, vertical_tab_strip_host_view_));
    GetBrowserViewLayout()->set_vertical_tab_strip_host(
        vertical_tab_strip_host_view_.get());
  }

  if (focus_mode_title_bar_view_) {
    GetBrowserViewLayout()->set_focus_mode_title_bar(
        focus_mode_title_bar_view_);
  }

  UpdateFocusModeState();
  EnsureFindBarHostViewIsLastChild();
}

void BraveBrowserView::RemovedFromWidget() {
#if BUILDFLAG(IS_WIN)
  raven_player_tray_.reset();
#endif
  focus_mode_observation_.Reset();
  BrowserView::RemovedFromWidget();
}

#if BUILDFLAG(IS_MAC)
views::View* BraveBrowserView::CreateMacOverlayView() {
  auto* overlay_view = BrowserView::CreateMacOverlayView();

  // Hover-expand (vertical tabs/sidebar) needs mouse events while the overlay
  // widget is focused instead of this window's main widget (ex, immersive
  // fullscreen). `browser_window_mouse_event_handler_` normally only monitors
  // the main widget, so add the overlay widgets it created above too.
  CHECK(browser_window_mouse_event_handler_);
  browser_window_mouse_event_handler_->AddOverlayWidget(overlay_widget());
  browser_window_mouse_event_handler_->AddOverlayWidget(tab_overlay_widget());

  return overlay_view;
}
#endif

bool BraveBrowserView::ShowBraveHelpBubbleView(const std::string& text) {
  if (page_info::features::IsShowBraveShieldsInPageInfoEnabled()) {
    // Shields in Page Info: no anchored toolbar / title-bar help target here.
    return false;
  }

  views::View* shield_icon = nullptr;
  if (web_app::AppBrowserController::IsWebApp(browser())) {
#if BUILDFLAG(ENABLE_EXTENSIONS)
    shield_icon = GetPwaShieldsToolbarButton();
#endif  // BUILDFLAG(ENABLE_EXTENSIONS)
  } else {
    auto* brave_location_bar_view =
        static_cast<BraveLocationBarView*>(GetLocationBarView());
    if (!brave_location_bar_view) {
      return false;
    }
    auto* c = brave_location_bar_view->brave_actions_contatiner_view();
    if (!c) {
      return false;
    }
    shield_icon = c->GetShieldsActionView();
  }
  if (!shield_icon || !shield_icon->GetVisible()) {
    return false;
  }

  // When help bubble is closed, this host view gets hidden.
  // For now, this help bubble host view is only used for shield icon, but it
  // could be re-used for other icons or views in the future.
  if (!brave_help_bubble_host_view_) {
    brave_help_bubble_host_view_ =
        AddChildView(std::make_unique<BraveHelpBubbleHostView>());
  }
  brave_help_bubble_host_view_->set_text(text);
  brave_help_bubble_host_view_->set_tracked_element(shield_icon);
  return brave_help_bubble_host_view_->Show();
}

void BraveBrowserView::LoadAccelerators() {
  if (base::FeatureList::IsEnabled(commands::features::kBraveCommands)) {
    auto* accelerator_service =
        commands::AcceleratorServiceFactory::GetForContext(
            browser()->GetProfile());
    if (accelerator_service) {
      accelerators_observation_.Observe(accelerator_service);
      return;
    }
  }
  BrowserView::LoadAccelerators();
}

void BraveBrowserView::OnTabStripModelChanged(
    TabStripModel* tab_strip_model,
    const TabStripModelChange& change,
    const TabStripSelectionChange& selection) {
  BrowserView::OnTabStripModelChanged(tab_strip_model, change, selection);

  if (change.type() != TabStripModelChange::kSelectionOnly) {
    // Stop tab cycling if tab is closed dusing the cycle.
    // This can happen when tab is closed by shortcut (ex, ctrl + F4).
    // After stopping, current tab cycling, new tab cycling will be started.
    StopTabCycling();
  }

  if (selection.active_tab_changed() && brave_help_bubble_host_view_ &&
      brave_help_bubble_host_view_->GetVisible()) {
    brave_help_bubble_host_view_->Hide();
  }

  if (selection.active_tab_changed()) {
    if (focus_mode_title_bar_view_ &&
        focus_mode_title_bar_view_->GetVisible()) {
      focus_mode_title_bar_view_->SetTab(
          browser()->GetTabStripModel()->GetActiveTab());
    }
  }
}

views::CloseRequestResult BraveBrowserView::OnWindowCloseRequested() {
#if BUILDFLAG(IS_WIN)
  if (HideRavenPlaybackWindow()) {
    return views::CloseRequestResult::kCannotClose;
  }
#endif
  if (auto* controller = WindowClosingConfirmController::From(browser());
      controller && controller->MaybeAskBeforeClosing()) {
    return views::CloseRequestResult::kCannotClose;
  }

  return BrowserView::OnWindowCloseRequested();
}

void BraveBrowserView::ConfirmBrowserCloseWithPendingDownloads(
    int download_count,
    UnloadController::DownloadCloseType dialog_type,
    base::OnceCallback<void(bool)> callback) {
  // Simulate user response.
  if (g_download_confirm_return_allow_for_testing) {
    base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE,
        base::BindOnce(std::move(callback),
                       *g_download_confirm_return_allow_for_testing));
    return;
  }
  BrowserView::ConfirmBrowserCloseWithPendingDownloads(
      download_count, dialog_type, std::move(callback));
}

bool BraveBrowserView::MaybeUpdateDevtools(content::WebContents* web_contents) {
  CHECK(!web_contents || web_contents == GetActiveWebContents())
      << "This method is supposed to be called only for the active web "
         "contents";

  // In BrowserView::MaybeUpdateDevtools(), there is assumption that
  // split tab is active when MultiContentsView shows split view now.
  // But, it could not when web panel is active and split view is opened
  // together. Early return to avoid crash from that.
  if (sidebar::IsWebPanelTab(browser_, web_contents) && IsInSplitView()) {
    return DevtoolsUIController::From(browser_)->UpdateDevtools(web_contents,
                                                                false);
  }

  bool result = BrowserView::MaybeUpdateDevtools(web_contents);

  // The devtools web view shares the contents area's corner radii, which are
  // applied at the end of a layout pass.
  InvalidateLayout();
  return result;
}

bool BraveBrowserView::MaybeUpdateSplitView(
    content::WebContents* web_contents) {
  // Don't need to update split view state if |web_contents| is web panel.
  // In BrowserView::MaybeUpdateSplitView(), there is assumption that
  // split tab is active when MultiContentsView shows split view now.
  // But, it could not when web panel is active and split view is opened
  // together. Early return to avoid crash from that. If |web_contents| is not
  // related with split tab, don't need to call base class' method.
  if (sidebar::IsWebPanelTab(browser_, web_contents) &&
      multi_contents_view_->IsInSplitView()) {
    return false;
  }

  return BrowserView::MaybeUpdateSplitView(web_contents);
}

void BraveBrowserView::OnWidgetActivationChanged(views::Widget* widget,
                                                 bool active) {
  BrowserView::OnWidgetActivationChanged(widget, active);
#if BUILDFLAG(IS_WIN)
  if (active) {
    RavenCheckOnce(browser());
  }
#endif

  // For updating sidebar's item state.
  // As we can activate other window's Talk tab with current window's sidebar
  // Talk item, sidebar Talk item should have activated state if other windows
  // have Talk tab. It would be complex to get updated when Talk tab is opened
  // from other windows. So, simply trying to update when window activation
  // state is changed. With this, active window could have correct sidebar
  // item state.
  if (sidebar_container_view_) {
    sidebar_container_view_->UpdateSidebarItemsState();
  }
}

void BraveBrowserView::OnWidgetWindowModalVisibilityChanged(
    views::Widget* widget,
    bool visible) {
  // We explicitly override this and don't call the parent class, because we
  // currently don't support scrim views for tab modals and thus don't want the
  // parent class to make the scrim view visible
}

void BraveBrowserView::ShowSplitView(bool focus_active_view) {
  BrowserView::ShowSplitView(focus_active_view);

  UpdateRoundedCornersUI();
}

void BraveBrowserView::HideSplitView() {
  BrowserView::HideSplitView();

  UpdateRoundedCornersUI();
}

void BraveBrowserView::ReparentTopContainerForEndOfImmersive() {
  if (VerticalTabController::From(browser())->ShouldShowBraveVerticalTabs() ||
      IsFocusModeEnabled(browser())) {
    return;
  }

  BrowserView::ReparentTopContainerForEndOfImmersive();
}

bool BraveBrowserView::ShouldDrawTabStrokes() const {
  // TODO(simonhong): We can return false always here as horizontal tab design
  // doesn't need additional stroke.
  // Delete all below code when horizontal tab feature flag is removed.
  if (tabs::HorizontalTabsUpdateEnabled()) {
    // We never automatically draw strokes around tabs. For pinned tabs, we draw
    // the stroke when generating the tab drawing path.
    return false;
  }

  if (!BrowserView::ShouldDrawTabStrokes()) {
    return false;
  }

  // Use a little bit lower minimum contrast ratio as our ratio is 1.08162
  // between default tab background and frame color of light theme.
  // With upstream's 1.3f minimum ratio, strokes are drawn and it causes weird
  // border lines in the tab group.
  // Set 1.0816f as a minimum ratio to prevent drawing stroke.
  // We don't need the stroke for our default light theme.
  // NOTE: We don't need to check features::kTabOutlinesInLowContrastThemes
  // enabled state. Although TabStrip::ShouldDrawTabStrokes() has related code,
  // that feature is already expired since cr82. See
  // chrome/browser/flag-metadata.json.
  const SkColor background_color = TabStyle::Get()->GetTabBackgroundColor(
      TabStyle::TabSelectionState::kActive, /*hovered=*/false,
      /*frame_active*/ true, GetColorProvider());
  const SkColor frame_color =
      GetFrameView()->GetFrameColor(BrowserFrameActiveState::kActive);
  const float contrast_ratio =
      color_utils::GetContrastRatio(background_color, frame_color);
  return contrast_ratio < kBraveMinimumContrastRatioForOutlines;
}

void BraveBrowserView::UpdateTabSearchBubbleHost() {
  if (!GetIsNormalType()) {
    return;
  }

  BrowserView::UpdateTabSearchBubbleHost();

  auto* tab_search_action = actions::ActionManager::Get().FindAction(
      kActionTabSearch, BrowserActions::From(browser_)->root_action_item());
  CHECK(tab_search_action);

  // As we use toolbar's combo button in vertical tab mode, host should be
  // re-initialzed with it.
  if (VerticalTabController::From(browser())->ShouldShowBraveVerticalTabs()) {
    auto* toolbar_view = views::AsViewClass<BraveToolbarView>(toolbar());
    auto* combo_button = toolbar_view->combo_button();
    tab_search_bubble_host_ = std::make_unique<TabSearchBubbleHost>(
        combo_button->end_button(), browser_.get());
    tab_search_bubble_host_->set_use_brave_vertical_tab();
    combo_button->SetTabSearchBubbleHost(tab_search_bubble_host_.get());

    tab_search_action->SetImage(
        ui::ImageModel::FromVectorIcon(kLeoWindowSearchIcon));
  } else {
    // In horizontal tab mode, we can use upstream's host as it refers tab
    // strip's combo button. We use that combo button. Just re-arranged its
    // position.
    tab_search_action->SetImage(
        ui::ImageModel::FromVectorIcon(kLeoCaratDownIcon));
  }
}

BraveMultiContentsView* BraveBrowserView::GetBraveMultiContentsView() const {
  return BraveMultiContentsView::From(multi_contents_view_);
}

bool BraveBrowserView::ShouldShowWindowTitle() const {
  if (BrowserView::ShouldShowWindowTitle()) {
    return true;
  }

  if (VerticalTabController::From(browser())
          ->ShouldShowWindowTitleForVerticalTabs()) {
    return true;
  }

  return false;
}

gfx::Size BraveBrowserView::GetContentsSize() const {
  // Brave's contents container insets the web view (its rounded corners border
  // and the reader mode toolbar), so report the size WebContents gets.
  return multi_contents_view_->GetActiveContentsView()->size();
}

void BraveBrowserView::UpdateRoundedCornersUI() {
  // Update various UI that can be affected by rounded corners. The contents
  // corner radii themselves are applied by the layout.
  UpdateVerticalTabStripBorder();
  UpdateSidePanelBorder();
  InvalidateLayout();
}

void BraveBrowserView::UpdateVerticalTabStripBorder() {
  // Vertical tab strip's border could be toggled based on split view state.
  if (vertical_tab_strip_container_view_) {
    vertical_tab_strip_container_view_->vertical_tab_strip_region_view()
        ->UpdateBorder();
  }
}

void BraveBrowserView::UpdateSidePanelBorder() {
  if (side_panel_) {
    side_panel_->SetRoundedBorderEnabled(
        ShouldUseBraveWebViewRoundedCornersForContents(browser_));
  }
}

void BraveBrowserView::OnSidebarControlViewVisibilityChanged() {
  // The panel's content corner radii depend on whether the sidebar control view
  // is visible (see brave::GetPanelContentsRoundedCorners()), so re-apply the
  // border to recompute them.
  if (side_panel_) {
    side_panel_->UpdateBorder();
  }
}

BraveShieldsToolbarButton* BraveBrowserView::GetPwaShieldsToolbarButton() {
  return pwa_shields_toolbar_button_.get();
}

void BraveBrowserView::SetPwaShieldsToolbarButton(
    BraveShieldsToolbarButton* button) {
  CHECK(!pwa_shields_toolbar_button_)
      << "PWA Shields toolbar button should only be set once";
  pwa_shields_toolbar_button_ = button;
}

void BraveBrowserView::OnActiveTabChanged(content::WebContents* old_contents,
                                          content::WebContents* new_contents,
                                          int index,
                                          int reason) {
  bool tab_change_in_split_view =
      IsTabChangeInSplitView(old_contents, new_contents);

  BrowserView::OnActiveTabChanged(old_contents, new_contents, index, reason);

  ObserveBookmarkTabHelper(new_contents);
  active_tab_will_discard_contents_subscription_ = {};
  active_tab_will_detach_subscription_ = {};
  if (auto* tab = new_contents
                      ? tabs::TabInterface::GetFromContents(new_contents)
                      : nullptr) {
    active_tab_will_discard_contents_subscription_ =
        tab->RegisterWillDiscardContents(base::BindRepeating(
            &BraveBrowserView::OnActiveTabWillDiscardContents,
            base::Unretained(this)));
    active_tab_will_detach_subscription_ =
        tab->RegisterWillDetach(base::BindRepeating(
            &BraveBrowserView::OnActiveTabWillDetach, base::Unretained(this)));
  }

  // Switching between tabs may change state that is relevant for focus mode
  // (e.g. when switching between an https tab and an http tab).
  UpdateFocusModeState();

  // In focus mode, when switching between tabs that aren't split-view pairs
  // temporarily reveal the location bar.
  if (focus_mode_top_overlay_ && !tab_change_in_split_view) {
    focus_mode_top_overlay_->RevealTemporarily(base::Seconds(2));
  }

  // Update UI after active tab changing is handled because
  // ShouldUseBraveWebViewRoundedCornersForContents() check split view UI for
  // rounded corners.
  UpdateRoundedCornersUI();

#if BUILDFLAG(ENABLE_SPEEDREADER)
  UpdateReaderModeToolbar();
#endif

  // Some managers need to consider tab's active state with web content's
  // visibility.
  if (old_contents) {
    auto* permission_manager =
        permissions::PermissionRequestManager::FromWebContents(old_contents);
    CHECK(permission_manager);
    permission_manager->OnTabActiveStateChanged(false);

    // web/tab modal dialog manger can get tab activation state fromm their
    // delegates.
    auto* web_modal_dialog_manager =
        web_modal::WebContentsModalDialogManager::FromWebContents(old_contents);
    CHECK(web_modal_dialog_manager);
    web_modal_dialog_manager->OnTabActiveStateChanged();

    auto* tab_modal_dialog_manager =
        javascript_dialogs::TabModalDialogManager::FromWebContents(
            old_contents);
    CHECK(tab_modal_dialog_manager);
    tab_modal_dialog_manager->OnTabActiveStateChanged();
  }

  if (new_contents) {
    auto* permission_manager =
        permissions::PermissionRequestManager::FromWebContents(new_contents);
    CHECK(permission_manager);
    permission_manager->OnTabActiveStateChanged(true);

    auto* web_modal_dialog_manager =
        web_modal::WebContentsModalDialogManager::FromWebContents(new_contents);
    CHECK(web_modal_dialog_manager);
    web_modal_dialog_manager->OnTabActiveStateChanged();

    auto* tab_modal_dialog_manager =
        javascript_dialogs::TabModalDialogManager::FromWebContents(
            new_contents);
    CHECK(tab_modal_dialog_manager);
    tab_modal_dialog_manager->OnTabActiveStateChanged();
  }
}

void BraveBrowserView::UpdateToolbar(content::WebContents* contents) {
  BrowserView::UpdateToolbar(contents);
  if (contents && GetWidget() &&
      (browser()->GetType() == BrowserWindowInterface::Type::TYPE_POPUP ||
       browser()->GetType() == BrowserWindowInterface::Type::TYPE_APP_POPUP)) {
    const GURL& player = contents->GetLastCommittedURL();
    const bool is_player = player.SchemeIs("chrome-extension") &&
        player.host() == "mnojpmjdmbbfmejpflffifhffcmidifd" &&
        player.path() == "/audio.html" &&
        player.query().starts_with("mini=");
    if (GetProperty(kRavenFloatingPlayer) != is_player) {
      SetProperty(kRavenFloatingPlayer, is_player);
      GetWidget()->SetZOrderLevel(is_player ? ui::ZOrderLevel::kFloatingWindow
                                          : ui::ZOrderLevel::kNormal);
    }
  }

#if BUILDFLAG(IS_WIN)
  if (GetWidget() && contents &&
      (browser()->GetType() == BrowserWindowInterface::Type::TYPE_POPUP ||
       browser()->GetType() == BrowserWindowInterface::Type::TYPE_APP_POPUP)) {
    // The floating property already checks the committed extension origin,
    // path and mini= prefix. Require a single positive numeric tab ID too.
    const GURL& url = contents->GetLastCommittedURL();
    const std::string_view query = url.query();
    int source_id = 0;
    const bool player = GetProperty(kRavenFloatingPlayer) &&
        !url.has_ref() && !url.has_username() && !url.has_password() &&
        !url.has_port() && query.size() > 5 &&
        query.find_first_not_of("0123456789", 5) == std::string_view::npos &&
        base::StringToInt(query.substr(5), &source_id) && source_id > 0;
    if (!player) {
      raven_player_tray_.reset();
    } else if (!raven_player_tray_ ||
               raven_player_tray_->tab_id() != source_id) {
      raven_player_tray_ =
          std::make_unique<RavenPlayerTray>(GetWidget(), source_id);
      if (GetWidget()->IsMinimized()) {
        raven_player_tray_->Minimized();
      }
    }
  }
#endif

  // Re-evaluate focus mode on every active-tab toolbar refresh. Same-tab
  // navigations that only change the security level between non-secure states
  // (e.g. an https page to a file:// page) do not produce a security-state
  // change, so `UpdateToolbarSecurityState` alone is not sufficient.
  UpdateFocusModeState();
}

bool BraveBrowserView::UpdateToolbarSecurityState() {
  bool state_changed = BrowserView::UpdateToolbarSecurityState();
  if (state_changed) {
    UpdateFocusModeState();
  }
  return state_changed;
}

bool BraveBrowserView::AcceleratorPressed(const ui::Accelerator& accelerator) {
  if (base::FeatureList::IsEnabled(tabs::kBraveSharedPinnedTabs) &&
      browser()->GetProfile()->GetPrefs()->GetBoolean(
          brave_tabs::kSharedPinnedTab)) {
    if (int command_id; FindCommandIdForAccelerator(accelerator, &command_id) &&
                        command_id == IDC_CLOSE_TAB) {
      auto* tab_strip_model = browser()->tab_strip_model();
      if (tab_strip_model->IsTabPinned(tab_strip_model->active_index())) {
        // Ignore CLOSE TAB command via accelerator if the tab is shared/dummy
        // pinned tab.
        return true;
      }
    }
  }
  return BrowserView::AcceleratorPressed(accelerator);
}

bool BraveBrowserView::IsInTabDragging() const {
  return browser_widget()->tab_drag_kind() == TabDragKind::kAllTabs;
}

void BraveBrowserView::ReadyToListenFullscreenChanges() {
  CHECK(ExclusiveAccessManager::From(browser_));

  if (vertical_tab_strip_container_view_) {
    vertical_tab_strip_container_view_->vertical_tab_strip_region_view()
        ->ListenFullscreenChanges();
  }
}

void BraveBrowserView::StopListeningFullscreenChanges() {
  CHECK(ExclusiveAccessManager::From(browser_));

  if (vertical_tab_strip_container_view_) {
    vertical_tab_strip_container_view_->vertical_tab_strip_region_view()
        ->StopListeningFullscreenChanges();
  }
}

void BraveBrowserView::HandleBrowserWindowMouseEvent(
    const ui::MouseEvent& event) {
  CHECK(event.type() == ui::EventType::kMouseMoved);

  // Use GetCursorScreenPoint() to get current mouse position in screen.
  // event.root_location_f() could not give in screen coordinate in some
  // situation.
  const gfx::PointF point_in_screen(
      display::Screen::Get()->GetCursorScreenPoint());

  if (sidebar_container_view_) {
    sidebar_container_view_->ShowSidebarOnMouseOver(point_in_screen);
  }

  if (vertical_tab_strip_container_view_ &&
      VerticalTabController::From(browser())->ShouldShowBraveVerticalTabs()) {
    vertical_tab_strip_container_view_->vertical_tab_strip_region_view()
        ->HandleMouseEvent(point_in_screen);
  }

  if (auto* region_view =
          views::AsViewClass<VerticalTabStripRegionView>(tab_strip_view())) {
    // When "Hide completely when collapsed" is enabled, the region view should
    // handle mouse move events accordingly.
    region_view->HandleMouseMoveEvent(point_in_screen);
  }
}

ClientFrameElementInfo BraveBrowserView::GetFrameElementInfo() const {
  ClientFrameElementInfo info = BrowserView::GetFrameElementInfo();
  if (VerticalTabController::From(browser())->ShouldShowBraveVerticalTabs()) {
    // In case of Brave vertical tabs, we don't want to show the tabstrip.
    info.tabstrip_preferred_height = 0;

#if BUILDFLAG(IS_WIN)
    // On Windows, we need to set |toolbar_minimum_height| to calculate
    // the correct caption button container height.
    // See BrowserFrameViewWin::TitlebarMaximizedVisualHeight().
    if (!VerticalTabController::From(browser())
             ->ShouldShowWindowTitleForVerticalTabs()) {
      info.toolbar_minimum_height = toolbar_->GetMinimumSize().height();
    }
#endif
  }
  return info;
}

void BraveBrowserView::OnImmersiveFullscreenExited() {
  BrowserView::OnImmersiveFullscreenExited();
  tab_strip_placement_->UpdatePlacement();
}

void BraveBrowserView::OnImmersiveModeControllerDestroyed() {
  // When the immersive mode controller is destroyed during browser teardown,
  // ensure that top-reveal views are returned to their original and expected
  // placement in order to avoid violating view heirarchy assumptions in the
  // immersive fullscreen controller.
  if (focus_mode_top_overlay_) {
    focus_mode_top_overlay_->Deactivate();
  }
  BrowserView::OnImmersiveModeControllerDestroyed();
}

bool BraveBrowserView::IsSidebarVisible() const {
  return sidebar_container_view_ && sidebar_container_view_->IsSidebarVisible();
}

void BraveBrowserView::UpdateContentsCornerRadii(
    const gfx::RoundedCornersF& corner_radii) {
  GetBraveMultiContentsView()->UpdateContentsCornerRadii(corner_radii);
}

void BraveBrowserView::UpdateFocusModeState() {
  bool enabled = IsFocusModeEnabled(browser());

  // If the location bar is showing a warning (e.g. http, cert errors, etc.),
  // configure the browser view as if Focus Mode is not enabled.
  if (enabled && ShouldDisableFocusModeForActiveTab()) {
    enabled = false;
  }

  if (focus_mode_top_overlay_) {
    if (enabled) {
      // Ensure that the overlay is at the end of the child list for correct
      // z-order rendering.
      ReorderChildView(focus_mode_top_overlay_, -1);
      focus_mode_top_overlay_->Activate();
    } else {
      focus_mode_top_overlay_->Deactivate();
    }
    EnsureFindBarHostViewIsLastChild();
    InvalidateLayout();
  }

  if (focus_mode_title_bar_view_) {
    focus_mode_title_bar_view_->SetVisible(enabled);
    focus_mode_title_bar_view_->SetTab(
        enabled ? browser()->tab_strip_model()->GetActiveTab() : nullptr);
  }

  const bool show_domain =
      enabled && features::kFocusModeUrlDisplay.Get() ==
                     features::FocusModeUrlDisplay::kMiniToolbar;
  if (show_domain != show_active_contents_domain_) {
    show_active_contents_domain_ = show_domain;
    GetBraveMultiContentsView()->OnShowActiveContentsDomainChanged();
  }

  // The toolbar is given extra horizontal padding in vertical tabs mode when
  // it is not hosted in the top overlay. Since the overlay's active state may
  // have changed, trigger an update of the horizontal padding.
  if (auto* toolbar_view = views::AsViewClass<BraveToolbarView>(toolbar())) {
    toolbar_view->UpdateHorizontalPadding();
  }
}

bool BraveBrowserView::ShouldDisableFocusModeForActiveTab() const {
  auto* location_bar = GetLocationBar();
  if (!location_bar) {
    return true;
  }
  auto* model = location_bar->GetLocationBarModel();
  if (!model) {
    return true;
  }
  auto level = model->GetSecurityLevel();
  return level != security_state::SecurityLevel::SECURE;
}

void BraveBrowserView::StartTabCycling() {
  tab_cycling_event_handler_ = std::make_unique<TabCyclingEventHandler>(this);
}

void BraveBrowserView::StopTabCycling() {
  tab_cycling_event_handler_.reset();
  static_cast<BraveTabStripModel*>(browser()->tab_strip_model())
      ->StopMRUCycling();
}

BEGIN_METADATA(BraveBrowserView)
END_METADATA

/* Copyright (c) 2019 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/webui/settings/brave_appearance_handler.h"
#include "chrome/browser/browser_process.h"

#include "base/check.h"
#include "base/check_op.h"
#include "base/functional/bind.h"
#include "base/metrics/histogram_macros.h"
#include "brave/browser/new_tab/new_tab_shows_options.h"
#include "brave/browser/profiles/profile_util.h"
#include "brave/components/constants/pref_names.h"
#include "brave/components/ntp_background_images/common/pref_names.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/search/instant_service.h"
#include "chrome/browser/search/instant_service_factory.h"
#include "chrome/browser/ui/browser_command_controller.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/exclusive_access/exclusive_access_manager.h"
#include "chrome/browser/ui/exclusive_access/fullscreen_controller.h"
#include "chrome/common/pref_names.h"
#include "components/prefs/pref_service.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/web_ui.h"

// Begin Raven bookmark helpers
// Local bookmarks only. No raw profile files, managed folders, account
// metadata, timestamps, favicons, tracking GUIDs or private session state.
#include <map>
#include <utility>
#include "base/strings/utf_string_conversions.h"
#include "chrome/browser/bookmarks/bookmark_model_factory.h"
#include "components/bookmarks/browser/bookmark_model.h"
#include "components/bookmarks/browser/bookmark_node.h"
#include "components/bookmarks/common/bookmark_pref_names.h"
#include "url/gurl.h"

namespace raven_backup {
using Node = bookmarks::BookmarkNode;
using Model = bookmarks::BookmarkModel;
constexpr int kMaxItems = 25000;
constexpr int kMaxLevels = 32;

bool SafeLink(const GURL& url) {
  return url.is_valid() && url.SchemeIsHTTPOrHTTPS() &&
         !url.has_username() && !url.has_password() && url.spec().size() <= 16384;
}

struct Budget {
  int count = 0;
  int skipped = 0;
  size_t left = 12 * 1024 * 1024;
  bool Take(size_t bytes) {
    if (++count > kMaxItems || bytes > left) {
      return false;
    }
    left -= bytes;
    return true;
  }
};

bool ExportFolder(const Node* parent, base::ListValue& result,
                  Budget& budget, int depth) {
  if (depth > kMaxLevels) {
    return false;
  }
  for (const auto& child : parent->children()) {
    if (child->is_url() && !SafeLink(child->url())) {
      ++budget.skipped;
      continue;
    }
    const auto title = base::UTF16ToUTF8(child->GetTitle());
    if (title.size() > 16384 || !budget.Take(title.size() + child->url().spec().size())) {
      return false;
    }
    base::DictValue entry;
    entry.Set("title", title);
    if (child->is_folder()) {
      base::ListValue children;
      if (!ExportFolder(child.get(), children, budget, depth + 1)) {
        return false;
      }
      entry.Set("children", std::move(children));
    } else {
      entry.Set("url", child->url().spec());
    }
    result.Append(std::move(entry));
  }
  return true;
}

// Recheck the entire tree in the browser before applying any additions.
// An empty folder is a folder, never a bookmark with a missing URL.
bool ValidateFolder(const base::ListValue& nodes, Budget& budget, int depth) {
  if (depth > kMaxLevels) {
    return false;
  }
  for (const auto& item : nodes) {
    const auto* entry = item.GetIfDict();
    if (!entry || entry->size() != 2) {
      return false;
    }
    const auto* title = entry->FindString("title");
    const auto* url = entry->FindString("url");
    const auto* children = entry->FindList("children");
    if (!title || title->size() > 16384 || (!url && !children) ||
        !budget.Take(title->size() + (url ? url->size() : 0))) {
      return false;
    }
    if (url && (url->size() > 16384 || !SafeLink(GURL(*url)))) {
      return false;
    }
    if (children && !ValidateFolder(*children, budget, depth + 1)) {
      return false;
    }
  }
  return true;
}

int MergeFolder(Model& model, const Node* parent, const base::ListValue& nodes) {
  // Consume each existing match once. This preserves intentional duplicate
  // bookmarks and identically named folders across repeated restores.
  using Key = std::pair<std::u16string, std::string>;
  std::multimap<Key, const Node*> matches;
  for (const auto& child : parent->children()) {
    matches.emplace(Key(child->GetTitle(), child->url().possibly_invalid_spec()), child.get());
  }
  int added = 0;
  for (const auto& item : nodes) {
    const auto& entry = item.GetDict();
    const auto title = base::UTF8ToUTF16(*entry.FindString("title"));
    const auto* url = entry.FindString("url");
    const GURL link = url ? GURL(*url) : GURL();
    const auto found = matches.find(Key(title, link.spec()));
    const Node* node = nullptr;
    if (found != matches.end() && found->second->is_folder() == !url) {
      node = found->second;
      matches.erase(found);
    } else {
      const size_t index = parent->children().size();
      node = url ? model.AddURL(parent, index, title, link)
                 : model.AddFolder(parent, index, title);
      ++added;
    }
    if (!url) {
      added += MergeFolder(model, node, *entry.FindList("children"));
    }
  }
  return added;
}

base::DictValue Transfer(Profile* profile, const base::Value* incoming) {
  base::DictValue result;
  if (!profile || !profile->IsRegularProfile()) {
    result.Set("error", "Open a regular Raven window to manage your profile.");
    return result;
  }
  auto* model = BookmarkModelFactory::GetForBrowserContext(profile);
  if (!model || !model->loaded()) {
    result.Set("error", "Bookmarks are still loading. Please try again.");
    return result;
  }
  const std::pair<const char*, const Node*> roots[] = {
      {"bar", model->bookmark_bar_node()}, {"other", model->other_node()},
      {"mobile", model->mobile_node()}};
  Budget budget;
  if (!incoming) {
    base::DictValue tree;
    for (const auto& [key, root] : roots) {
      base::ListValue children;
      if (!ExportFolder(root, children, budget, 0)) {
        result.Set("error", "Your bookmark library exceeds the backup limits.");
        return result;
      }
      tree.Set(key, std::move(children));
    }
    result.Set("bookmarks", std::move(tree));
    result.Set("skipped", budget.skipped);
    return result;
  }
  if (!profile->GetPrefs()->GetBoolean(bookmarks::prefs::kEditBookmarksEnabled)) {
    result.Set("error", "Your organization has disabled bookmark editing.");
    return result;
  }
  const auto* tree = incoming->GetIfDict();
  for (const auto& [key, root] : roots) {
    const auto* items = tree ? tree->FindList(key) : nullptr;
    if (!items || tree->size() != 3 || !ValidateFolder(*items, budget, 0)) {
      result.Set("error", "The bookmark data is invalid or too large.");
      return result;
    }
  }
  int added = 0;
  model->BeginExtensiveChanges();
  for (const auto& [key, root] : roots) {
    added += MergeFolder(*model, root, *tree->FindList(key));
  }
  model->EndExtensiveChanges();
  result.Set("added", added);
  return result;
}
}  // namespace raven_backup

#if BUILDFLAG(IS_WIN)
void RavenHandleUpdateAction(const std::string& action);
#endif

BraveAppearanceHandler::BraveAppearanceHandler() = default;

BraveAppearanceHandler::~BraveAppearanceHandler() {
  if (command_updater_) {
    command_updater_->RemoveCommandObserver(IDC_TOGGLE_VERTICAL_TABS, this);
  }
}

// TODO(simonhong): Use separate handler for NTP settings.
void BraveAppearanceHandler::RegisterMessages() {
  profile_ = Profile::FromWebUI(web_ui());
// Raven release handler begin
  web_ui()->RegisterMessageCallback(
      "getRavenReleaseStatus",
      base::BindRepeating(
          [](BraveAppearanceHandler* handler, const base::ListValue& args) {
            CHECK_EQ(args.size(), 1U);
            handler->AllowJavascript();
            std::string status = "disabled";
#if BUILDFLAG(IS_WIN)
            if (handler->profile_->IsRegularProfile()) {
              status = g_browser_process->local_state()->GetString(
                  "raven.releases.status");
            }
#endif
            handler->ResolveJavascriptCallback(args[0], base::Value(status));
          },
          base::Unretained(this)));
#if BUILDFLAG(IS_WIN)
  web_ui()->RegisterMessageCallback(
      "ravenUpdateRequiringGesture",
      base::BindRepeating(
          [](BraveAppearanceHandler* handler, const base::ListValue& args) {
            if (handler->profile_->IsRegularProfile() &&
                !handler->profile_->IsOffTheRecord() && args.size() == 1U &&
                args[0].is_string()) {
              RavenHandleUpdateAction(args[0].GetString());
            }
          },
          base::Unretained(this)));
#endif
// Raven release handler end
  // Raven profile transfer
  web_ui()->RegisterMessageCallback(
      "ravenTransferBookmarks",
      base::BindRepeating(
          [](BraveAppearanceHandler* handler, const base::ListValue& args) {
            if (args.empty() || !args[0].is_string() || args.size() > 2) {
              return;
            }
            handler->AllowJavascript();
            auto result = raven_backup::Transfer(
                handler->profile_, args.size() == 2 ? &args[1] : nullptr);
            handler->ResolveJavascriptCallback(args[0], base::Value(std::move(result)));
          },
          base::Unretained(this)));
  // End Raven profile transfer
  profile_state_change_registrar_.Init(profile_->GetPrefs());
  profile_state_change_registrar_.Add(
      kNewTabPageShowsOptions,
      base::BindRepeating(&BraveAppearanceHandler::OnPreferenceChanged,
                          base::Unretained(this)));
  profile_state_change_registrar_.Add(
      prefs::kHomePageIsNewTabPage,
      base::BindRepeating(&BraveAppearanceHandler::OnPreferenceChanged,
                          base::Unretained(this)));
  profile_state_change_registrar_.Add(
      prefs::kHomePage,
      base::BindRepeating(&BraveAppearanceHandler::OnPreferenceChanged,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "getNewTabShowsOptionsList",
      base::BindRepeating(&BraveAppearanceHandler::GetNewTabShowsOptionsList,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "shouldShowNewTabDashboardSettings",
      base::BindRepeating(
          &BraveAppearanceHandler::ShouldShowNewTabDashboardSettings,
          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "getIsVerticalTabsToggleEnabled",
      base::BindRepeating(
          &BraveAppearanceHandler::GetIsVerticalTabsToggleEnabled,
          base::Unretained(this)));

  if (auto* tab = tabs::TabInterface::MaybeGetFromContents(
          web_ui()->GetWebContents())) {
    auto* browser_window_interface = tab->GetBrowserWindowInterface();
    command_updater_ =
        chrome::BrowserCommandController::From(browser_window_interface);
    command_updater_->AddCommandObserver(IDC_TOGGLE_VERTICAL_TABS, this);

    web_ui()->RegisterMessageCallback(
        "getIsCompactModeToggleEnabled",
        base::BindRepeating(
            &BraveAppearanceHandler::GetIsCompactModeToggleEnabled,
            base::Unretained(this)));

#if BUILDFLAG(IS_MAC)
    // Unretained() is safe: |fullscreen_subscription_| is a member, so it
    // unsubscribes this callback on our destruction, before |this| dangles.
    fullscreen_subscription_ =
        ExclusiveAccessManager::From(browser_window_interface)
            ->fullscreen_controller()
            ->RegisterOnFullscreenStateChanged(base::BindRepeating(
                &BraveAppearanceHandler::OnFullscreenStateChanged,
                base::Unretained(this)));
#endif
  }
}

void BraveAppearanceHandler::EnabledStateChangedForCommand(int id,
                                                           bool enabled) {
  DCHECK_EQ(id, IDC_TOGGLE_VERTICAL_TABS);
  if (IsJavascriptAllowed()) {
    FireWebUIListener("vertical-tabs-toggle-enabled-changed",
                      base::Value(enabled));
  }
}

bool BraveAppearanceHandler::IsCompactModeToggleEnabled() {
#if BUILDFLAG(IS_MAC)
  auto* tab =
      tabs::TabInterface::MaybeGetFromContents(web_ui()->GetWebContents());
  if (!tab) {
    return true;
  }

  auto* browser_window_interface = tab->GetBrowserWindowInterface();
  auto* exclusive_access_manager =
      browser_window_interface
          ? ExclusiveAccessManager::From(browser_window_interface)
          : nullptr;

  // Compact mode is incompatible with immersive fullscreen (see
  // WindowFeatureController::UsesImmersiveFullscreenMode()), so the toggle
  // is disabled while the browser window is fullscreen. Uses
  // IsFullscreenForBrowser() rather than the raw window fullscreen state so
  // that tab-initiated fullscreen (e.g. a fullscreened video) doesn't disable
  // the toggle.
  return !exclusive_access_manager ||
         !exclusive_access_manager->fullscreen_controller()
              ->IsFullscreenForBrowser();
#else
  return true;
#endif
}

void BraveAppearanceHandler::OnFullscreenStateChanged() {
  if (IsJavascriptAllowed()) {
    FireWebUIListener("compact-mode-toggle-enabled-changed",
                      base::Value(IsCompactModeToggleEnabled()));
  }
}

void BraveAppearanceHandler::GetIsCompactModeToggleEnabled(
    const base::ListValue& args) {
  CHECK_EQ(args.size(), 1U);
  AllowJavascript();
  ResolveJavascriptCallback(args[0], base::Value(IsCompactModeToggleEnabled()));
}

void BraveAppearanceHandler::OnPreferenceChanged(const std::string& pref_name) {
  if (IsJavascriptAllowed()) {
    if (pref_name == kNewTabPageShowsOptions || pref_name == prefs::kHomePage ||
        pref_name == prefs::kHomePageIsNewTabPage) {
      FireWebUIListener(
          "show-new-tab-dashboard-settings-changed",
          base::Value(brave::ShouldNewTabShowDashboard(profile_)));
      return;
    }
  }
}

void BraveAppearanceHandler::GetNewTabShowsOptionsList(
    const base::ListValue& args) {
  CHECK_EQ(args.size(), 1U);
  AllowJavascript();
  ResolveJavascriptCallback(
      args[0], base::Value(brave::GetNewTabShowsOptionsList(profile_)));
}

void BraveAppearanceHandler::ShouldShowNewTabDashboardSettings(
    const base::ListValue& args) {
  CHECK_EQ(args.size(), 1U);
  AllowJavascript();
  ResolveJavascriptCallback(
      args[0], base::Value(brave::ShouldNewTabShowDashboard(profile_)));
}

void BraveAppearanceHandler::GetIsVerticalTabsToggleEnabled(
    const base::ListValue& args) {
  CHECK_EQ(args.size(), 1U);
  AllowJavascript();
  const bool enabled = !command_updater_ || command_updater_->IsCommandEnabled(
                                                IDC_TOGGLE_VERTICAL_TABS);
  ResolveJavascriptCallback(args[0], base::Value(enabled));
}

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

#if BUILDFLAG(IS_WIN)
void RavenHandleUpdateAction(const std::string& action);
#endif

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

struct MergePlan {
  int folders = 0;
  int links = 0;
  int matched = 0;
};

void MergeFolder(Model& model, const Node* parent, const base::ListValue& nodes,
                 MergePlan& plan, bool preview) {
  // Consume each existing match once. This preserves intentional duplicate
  // bookmarks and identically named folders across repeated restores.
  using Key = std::pair<std::u16string, std::string>;
  std::multimap<Key, const Node*> matches;
  if (parent) {
    for (const auto& child : parent->children()) {
      matches.emplace(Key(child->GetTitle(), child->url().possibly_invalid_spec()), child.get());
    }
  }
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
      ++plan.matched;
    } else {
      if (!preview) {
        const size_t index = parent->children().size();
        node = url ? model.AddURL(parent, index, title, link)
                   : model.AddFolder(parent, index, title);
      }
      if (url) {
        ++plan.links;
      } else {
        ++plan.folders;
      }
    }
    if (!url) {
      MergeFolder(model, node, *entry.FindList("children"), plan, preview);
    }
  }
}

base::DictValue Transfer(Profile* profile, const base::Value* incoming,
                         bool preview) {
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
  MergePlan plan;
  if (!preview) {
    model->BeginExtensiveChanges();
  }
  for (const auto& [key, root] : roots) {
    MergeFolder(*model, root, *tree->FindList(key), plan, preview);
  }
  if (!preview) {
    model->EndExtensiveChanges();
  }
  result.Set("added", plan.links + plan.folders);
  result.Set("links", plan.links);
  result.Set("folders", plan.folders);
  result.Set("matched", plan.matched);
  return result;
}
}  // namespace raven_backup
// Transfer only Raven's Home shortcuts and translation choices. No caller
// selects an origin, extension ID, storage area, filename or arbitrary key.
#include "base/containers/span.h"
#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/strings/string_util.h"
#include "components/services/storage/public/mojom/local_storage_control.mojom.h"
#include "content/public/browser/storage_partition.h"
#include "extensions/browser/api/storage/storage_area_namespace.h"
#include "extensions/browser/api/storage/storage_frontend.h"
#include "extensions/browser/extension_registry.h"
#include "extensions/common/extension.h"
#include "mojo/public/cpp/bindings/remote.h"
#include "third_party/blink/public/common/storage_key/storage_key.h"
#include "third_party/blink/public/mojom/dom_storage/storage_area.mojom.h"
#include "url/origin.h"

namespace raven_backup {
using Reply = base::OnceCallback<void(base::DictValue)>;

base::DictValue PortableResult(bool success) {
  base::DictValue result;
  result.Set("ok", success);
  return result;
}

bool ValidShortcuts(const base::ListValue& links) {
  if (links.size() > 18) {
    return false;
  }
  for (const auto& link : links) {
    const auto* entry = link.GetIfDict();
    const auto* name = entry ? entry->FindString("name") : nullptr;
    const auto* url = entry ? entry->FindString("url") : nullptr;
    if (!name || !url || entry->size() != 2 || name->empty() ||
        base::UTF8ToUTF16(*name).size() > 48 || url->size() > 4096 ||
        !SafeLink(GURL(*url))) {
      return false;
    }
  }
  return true;
}

// Blink local storage strings have a one-byte prefix indicating Latin-1 (1)
// or native-endian UTF-16 (0). Use the storage service to notify open tabs.
class HomeTransfer {
 public:
  static void Start(Profile* profile, const base::Value* input, Reply reply) {
    std::optional<std::string> write;
    if (input) {
      if (!input->is_list() || !ValidShortcuts(input->GetList()) ||
          !(write = base::WriteJson(*input)).has_value()) {
        std::move(reply).Run(PortableResult(false));
        return;
      }
    }
    new HomeTransfer(profile, std::move(write), std::move(reply));
  }

 private:
  HomeTransfer(Profile* profile, std::optional<std::string> write, Reply reply)
      : write_(std::move(write)), reply_(std::move(reply)) {
    auto key = blink::StorageKey::CreateFirstParty(
        url::Origin::Create(GURL("chrome://newtab/")));
    profile->GetDefaultStoragePartition()->GetLocalStorageControl()->BindStorageArea(
        key, area_.BindNewPipeAndPassReceiver());
    area_.set_disconnect_handler(base::BindOnce(&HomeTransfer::Finish,
                                                 weak_.GetWeakPtr(), false));
    area_->GetAll(mojo::NullRemote(), base::BindOnce(&HomeTransfer::Read,
                                                    weak_.GetWeakPtr()));
  }

  void Read(std::vector<blink::mojom::KeyValuePtr> entries) {
    constexpr std::string_view name = "raven.home.shortcuts.v1";
    std::vector<uint8_t> key{1};
    key.insert(key.end(), name.begin(), name.end());
    std::optional<std::vector<uint8_t>> old;
    for (auto& entry : entries) {
      if (entry->key == key) {
        old = std::move(entry->value);
        break;
      }
    }
    if (write_) {
      std::vector<uint8_t> data{0};
      const auto text = base::UTF8ToUTF16(*write_);
      const auto bytes = base::as_byte_span(text);
      data.insert(data.end(), bytes.begin(), bytes.end());
      area_->Put(key, data, old, nullptr,
                 base::BindOnce(&HomeTransfer::Finish, weak_.GetWeakPtr()));
      return;
    }
    if (old) {
      if (old->empty() || old->size() > 256 * 1024) {
        Finish(false);
        return;
      }
      const auto bytes = base::span(*old).subspan(1u);
      std::u16string text;
      if (old->front() == 1) {
        text.assign(bytes.begin(), bytes.end());
      } else if (old->front() == 0 && bytes.size() % sizeof(char16_t) == 0) {
        text.resize(bytes.size() / sizeof(char16_t));
        base::as_writable_byte_span(text).copy_from(bytes);
      } else {
        Finish(false);
        return;
      }
      links_ = base::JSONReader::ReadList(base::UTF16ToUTF8(text),
                                          base::JSON_PARSE_RFC);
      if (!links_ || !ValidShortcuts(*links_)) {
        Finish(false);
        return;
      }
    }
    Finish(true);
  }

  void Finish(bool success) {
    auto result = PortableResult(success);
    if (success && links_) {
      result.Set("value", std::move(*links_));
    }
    std::move(reply_).Run(std::move(result));
    delete this;
  }

  std::optional<std::string> write_;
  Reply reply_;
  std::optional<base::ListValue> links_;
  mojo::Remote<blink::mojom::StorageArea> area_;
  base::WeakPtrFactory<HomeTransfer> weak_{this};
};

bool ValidTranslation(const base::DictValue& data) {
  for (auto [name, value] : data) {
    if (name == "target") {
      if (!value.is_string() || value.GetString().empty() ||
          value.GetString().size() > 16 ||
          !base::ContainsOnlyChars(value.GetString(),
              "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-")) {
        return false;
      }
    } else if ((name != "offers" && name != "oneClick") || !value.is_bool()) {
      return false;
    }
  }
  return true;
}

void Portable(Profile* profile, const std::string& section,
              const base::Value* input, Reply reply) {
  if (!profile || !profile->IsRegularProfile()) {
    std::move(reply).Run(PortableResult(false));
    return;
  }
  if (section == "home") {
    HomeTransfer::Start(profile, input, std::move(reply));
    return;
  }
  auto* frontend = extensions::StorageFrontend::Get(profile);
  auto* registry = extensions::ExtensionRegistry::Get(profile);
  constexpr char kTranslator[] = "hhabfgghppmlbjkfifmfkmafbhmhkgnj";
  const auto* extension = registry
      ? registry->enabled_extensions().GetByID(kTranslator) : nullptr;
  if (section != "translation" || !frontend || !extension ||
      (input && (!input->is_dict() || !ValidTranslation(input->GetDict())))) {
    std::move(reply).Run(PortableResult(false));
    return;
  }
  constexpr auto area = extensions::StorageAreaNamespace::kLocal;
  if (input) {
    frontend->Set(extension, area, input->GetDict().Clone(), base::BindOnce(
        [](Reply cb, extensions::StorageFrontend::ResultStatus status) {
          std::move(cb).Run(PortableResult(status.success));
        }, std::move(reply)));
    return;
  }
  frontend->GetValues(extension, area,
      std::vector<std::string>{"target", "offers", "oneClick"},
      base::BindOnce([](Reply cb, extensions::StorageFrontend::GetResult data) {
        auto result = PortableResult(false);
        if (data.status.success && data.data && ValidTranslation(*data.data)) {
          result.Set("ok", true);
          result.Set("value", std::move(*data.data));
        }
        std::move(cb).Run(std::move(result));
      }, std::move(reply)));
}
}  // namespace raven_backup

BraveAppearanceHandler::BraveAppearanceHandler() = default;

void BraveAppearanceHandler::OnJavascriptDisallowed() {
  raven_backup_weak_.InvalidateWeakPtrs();
  raven_release_changes_.Reset();
}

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
            if (handler->profile_->IsRegularProfile() &&
                !handler->profile_->IsOffTheRecord() &&
                !handler->profile_->IsGuestSession()) {
              auto* prefs = g_browser_process->local_state();
              auto& changes = handler->raven_release_changes_;
              if (changes.IsEmpty()) {
                changes.Init(prefs);
                changes.Add("raven.releases.status", base::BindRepeating(
                    [](BraveAppearanceHandler* self) {
                      if (self->IsJavascriptAllowed()) {
                        self->FireWebUIListener("raven-release-status",
                            g_browser_process->local_state()->GetString(
                                "raven.releases.status"));
                      }
                    }, base::Unretained(handler)));
              }
              status = prefs->GetString("raven.releases.status");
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
                !handler->profile_->IsOffTheRecord() &&
                !handler->profile_->IsGuestSession() && args.size() == 2U &&
                args[0].is_string() && args[1].is_string() &&
                args[1].GetString() == g_browser_process->local_state()->GetString(
                    "raven.releases.status")) {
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
            if (args.empty() || !args[0].is_string() || args.size() > 3 ||
                (args.size() == 3 && !args[2].is_bool())) {
              return;
            }
            handler->AllowJavascript();
            auto result = raven_backup::Transfer(
                handler->profile_, args.size() >= 2 ? &args[1] : nullptr,
                args.size() == 3 && args[2].GetBool());
            handler->ResolveJavascriptCallback(args[0], base::Value(std::move(result)));
          },
          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "ravenTransferPortable",
      base::BindRepeating(
          [](BraveAppearanceHandler* handler, const base::ListValue& args) {
            if (args.size() < 2 || args.size() > 3 || !args[0].is_string() ||
                !args[1].is_string()) {
              return;
            }
            handler->AllowJavascript();
            raven_backup::Portable(
                handler->profile_, args[1].GetString(),
                args.size() == 3 ? &args[2] : nullptr,
                base::BindOnce(
                    [](base::WeakPtr<BraveAppearanceHandler> owner,
                       const std::string& callback, base::DictValue data) {
                      if (owner && owner->IsJavascriptAllowed()) {
                        owner->ResolveJavascriptCallback(base::Value(callback),
                                                         base::Value(std::move(data)));
                      }
                    },
                    handler->raven_backup_weak_.GetWeakPtr(),
                    args[0].GetString()));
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

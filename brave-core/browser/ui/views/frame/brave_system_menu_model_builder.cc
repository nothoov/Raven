/* Copyright (c) 2024 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/views/frame/brave_system_menu_model_builder.h"

#include "brave/app/brave_command_ids.h"
#include "brave/browser/ui/focus_mode/focus_mode_utils.h"
#include "brave/browser/ui/tabs/public/vertical_tab_controller.h"
#include "brave/grit/brave_generated_resources.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/browser/browser_process.h"
#include "chrome/grit/generated_resources.h"
#include "ui/base/l10n/l10n_util.h"
#include "chrome/browser/ui/immersive/immersive_mode_controller.h"
#include "ui/menus/simple_menu_model.h"

BraveSystemMenuModelBuilder::BraveSystemMenuModelBuilder(
    ui::AcceleratorProvider* provider, BrowserWindowInterface* browser)
    : SystemMenuModelBuilder(provider, browser) {}

BraveSystemMenuModelBuilder::~BraveSystemMenuModelBuilder() = default;

void BraveSystemMenuModelBuilder::InsertBraveSystemMenuForBrowserWindow(
    ui::SimpleMenuModel* model) {
  std::optional<size_t> insert_after =
      model->GetIndexOfCommandId(IDC_BOOKMARK_ALL_TABS);

  auto get_next_position = [&]() -> std::optional<size_t> {
    if (insert_after) {
      insert_after.value() += 1;
    }
    return insert_after;
  };

  {
    // Remove the upstream controls even without a vertical controller.
    // Upstream unconditionally adds its own vertical-tabs toggle plus a "Send
    // feedback about the tab strip" item (preceded by a separator) to the menu
    // built by the base class above. Remove them here so they don't duplicate
    // the vertical tabs item we insert below.
    if (auto feedback_index =
            model->GetIndexOfCommandId(IDC_VERTICAL_TABS_SEND_FEEDBACK)) {
      model->RemoveItemAt(*feedback_index);
    }
    if (auto toggle_index =
            model->GetIndexOfCommandId(IDC_TOGGLE_VERTICAL_TABS)) {
      size_t index = *toggle_index;
      model->RemoveItemAt(index);
      if (index > 0 &&
          model->GetTypeAt(index - 1) == ui::MenuModel::TYPE_SEPARATOR) {
        model->RemoveItemAt(index - 1);
      }
    }

    insert_after = model->GetIndexOfCommandId(IDC_BOOKMARK_ALL_TABS);
  }

  // Keep these next to other controls for customizing the tab strip,
  // even in a window where tab search is unavailable.
  {
    const size_t pos = model->GetIndexOfCommandId(IDC_TAB_SEARCH_TOGGLE_PIN)
                           .value_or(model->GetItemCount());
    const auto& locale = g_browser_process->GetApplicationLocale();
    const bool german = locale == "de" || locale.starts_with("de-");
    model->InsertCheckItemAt(pos, raven::kToggleMenuBar,
                             german ? u"Menüleiste" : u"Menu Bar");
    bookmarks_toolbar_menu_ =
        std::make_unique<ui::SimpleMenuModel>(&menu_delegate_);
    bookmarks_toolbar_menu_->AddRadioItemWithStringId(
        IDC_BOOKMARK_BAR_SUBMENU_ALWAYS_SHOW,
        IDS_BOOKMARK_BAR_SUBMENU_ALWAYS_SHOW, IDC_BOOKMARK_BAR_SUBMENU);
    bookmarks_toolbar_menu_->AddRadioItemWithStringId(
        IDC_BOOKMARK_BAR_SUBMENU_ONLY_ON_NTP,
        IDS_BOOKMARK_BAR_SUBMENU_ONLY_ON_NTP, IDC_BOOKMARK_BAR_SUBMENU);
    bookmarks_toolbar_menu_->AddRadioItemWithStringId(
        IDC_BOOKMARK_BAR_SUBMENU_ALWAYS_HIDE,
        IDS_BOOKMARK_BAR_SUBMENU_ALWAYS_HIDE, IDC_BOOKMARK_BAR_SUBMENU);
    std::u16string label =
        l10n_util::GetStringUTF16(IDS_BOOKMARK_BAR_SUBMENU_LABEL);
    if (german) {
      label = u"Lesezeichen-Symbolleiste";
    } else if (locale.starts_with("en")) {
      label = u"Bookmarks Toolbar";
    }
    model->InsertSubMenuAt(pos + 1, IDC_BOOKMARK_BAR_SUBMENU, label,
                           bookmarks_toolbar_menu_.get());
  }

  if (BrowserSupportsFocusMode(browser())) {
    if (!ImmersiveModeController::From(browser())->IsEnabled()) {
      if (auto pos = get_next_position()) {
        model->InsertCheckItemWithStringIdAt(pos.value(), IDC_TOGGLE_FOCUS_MODE,
                                             IDS_SYSTEM_MENU_FOCUS_MODE);
      }
    }
  }
}

void BraveSystemMenuModelBuilder::BuildSystemMenuForBrowserWindow(
    ui::SimpleMenuModel* model) {
  SystemMenuModelBuilder::BuildSystemMenuForBrowserWindow(model);
  InsertBraveSystemMenuForBrowserWindow(model);
}

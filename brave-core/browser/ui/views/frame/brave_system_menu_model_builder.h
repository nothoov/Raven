/* Copyright (c) 2024 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_VIEWS_FRAME_BRAVE_SYSTEM_MENU_MODEL_BUILDER_H_
#define BRAVE_BROWSER_UI_VIEWS_FRAME_BRAVE_SYSTEM_MENU_MODEL_BUILDER_H_

#include "chrome/browser/ui/views/frame/system_menu_model_builder.h"

namespace raven {
inline constexpr int kToggleMenuBar = 56480;
inline constexpr char kShowMenuBarPref[] = "raven.show_menu_bar";
}  // namespace raven

// This class can be used to update toolbar/frame context menus.
class BraveSystemMenuModelBuilder : public SystemMenuModelBuilder {
 public:
  BraveSystemMenuModelBuilder(ui::AcceleratorProvider* provider,
                              BrowserWindowInterface* browser);
  ~BraveSystemMenuModelBuilder() override;

 private:
  // SystemMenuModelBuilder
  void BuildSystemMenuForBrowserWindow(ui::SimpleMenuModel* model) override;

  void InsertBraveSystemMenuForBrowserWindow(ui::SimpleMenuModel* model);

  std::unique_ptr<ui::SimpleMenuModel> bookmarks_toolbar_menu_;
};

#endif  // BRAVE_BROWSER_UI_VIEWS_FRAME_BRAVE_SYSTEM_MENU_MODEL_BUILDER_H_

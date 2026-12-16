/* Copyright (c) 2024 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/views/bookmarks/brave_bookmark_bar_view.h"

#include "brave/browser/ui/bookmark/brave_bookmark_prefs.h"
#include "chrome/browser/bookmarks/bookmark_parent_folder.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/views/bookmarks/saved_tab_groups/saved_tab_group_bar.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "components/bookmarks/browser/bookmark_model.h"
#include "components/browser_apis/ui_controllers/bookmark_bar/bookmark_bar_ui_controller.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/views/controls/button/menu_button.h"

BraveBookmarkBarView::BraveBookmarkBarView(
    BrowserWindowInterface* browser,
    std::unique_ptr<bookmark_bar_api::BookmarkBarUIController> controller,
    BrowserView* browser_view)
    : BookmarkBarView(browser, std::move(controller), browser_view) {
  show_all_bookmarks_button_pref_.Init(
      brave::bookmarks::prefs::kShowAllBookmarksButton,
      browser_->GetProfile()->GetPrefs(),
      base::BindRepeating(
          &BraveBookmarkBarView::OnShowAllBookmarksButtonPrefChanged,
          base::Unretained(this)));

  MaybeUpdateOtherAndManagedButtonsVisibility();
}

BraveBookmarkBarView::~BraveBookmarkBarView() = default;

bool BraveBookmarkBarView::HasVisibleBarContent() const {
  return (bookmark_service_ && bookmark_service_->loaded() &&
          bookmark_service_->GetChildrenCount(
              BookmarkParentFolder::BookmarkBarFolder()) > 0) ||
         (managed_bookmarks_button_ && managed_bookmarks_button_->GetVisible()) ||
         (all_bookmarks_button_ && all_bookmarks_button_->GetVisible()) ||
         (apps_page_shortcut_ && apps_page_shortcut_->GetVisible()) ||
         (saved_tab_group_bar_ && saved_tab_group_bar_->GetVisible() &&
          !saved_tab_group_bar_->GetSavedTabGroupButtons().empty());
}

gfx::Size BraveBookmarkBarView::CalculatePreferredSize(
    const views::SizeBounds& available_size) const {
  return HasVisibleBarContent()
             ? BookmarkBarView::CalculatePreferredSize(available_size)
             : gfx::Size();
}

gfx::Size BraveBookmarkBarView::GetMinimumSize() const {
  return HasVisibleBarContent() ? BookmarkBarView::GetMinimumSize()
                                : gfx::Size();
}

void BraveBookmarkBarView::MaybeUpdateOtherAndManagedButtonsVisibility() {
  if (bookmark_service_ && bookmark_service_->bookmark_model() &&
      bookmark_service_->bookmark_model()->loaded()) {
    UpdateOtherAndManagedButtonsVisibility();
  }
}

bool BraveBookmarkBarView::UpdateOtherAndManagedButtonsVisibility() {
  bool result = BookmarkBarView::UpdateOtherAndManagedButtonsVisibility();
  if (all_bookmarks_button_ && all_bookmarks_button_->GetVisible() &&
      !show_all_bookmarks_button_pref_.GetValue()) {
    all_bookmarks_button_->SetVisible(false);
    UpdateBookmarksSeparatorVisibility();
    return true;
  }
  return result;
}

void BraveBookmarkBarView::OnShowAllBookmarksButtonPrefChanged() {
  if (UpdateOtherAndManagedButtonsVisibility()) {
    UpdateBookmarksSeparatorVisibility();
    LayoutAndPaint();
  }
}

BEGIN_METADATA(BraveBookmarkBarView)
END_METADATA

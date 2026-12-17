// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/browser/ui/window_closing_confirm/window_closing_confirm_dialog_view.h"

#include <memory>
#include <utility>

#include "base/check_is_test.h"
#include "base/functional/bind.h"
#include "base/functional/callback.h"
#include "base/no_destructor.h"
#include "brave/components/constants/pref_names.h"
#include "brave/components/vector_icons/vector_icons.h"
#include "brave/grit/brave_generated_resources.h"
#include "build/build_config.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/grit/branded_strings.h"
#include "components/constrained_window/constrained_window_views.h"
#include "components/prefs/pref_service.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/base/models/image_model.h"
#include "ui/color/color_id.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/geometry/insets.h"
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

base::RepeatingCallback<void(views::DialogDelegateView*)>&
GetCreationCallbackForTesting() {
  static base::NoDestructor<
      base::RepeatingCallback<void(views::DialogDelegateView*)>>
      callback;
  return *callback;
}

gfx::FontList GetFont(int font_size, gfx::Font::Weight weight) {
  gfx::FontList font_list;
  return font_list.DeriveWithSizeDelta(font_size - font_list.GetFontSize())
      .DeriveWithWeight(weight);
}

}  // namespace

// Subclass for custom font.
class DontAskAgainCheckbox : public views::Checkbox {
  METADATA_HEADER(DontAskAgainCheckbox, views::Checkbox)
 public:
  using views::Checkbox::Checkbox;
  ~DontAskAgainCheckbox() override = default;
  DontAskAgainCheckbox(const DontAskAgainCheckbox&) = delete;
  DontAskAgainCheckbox& operator=(const DontAskAgainCheckbox&) = delete;

  void SetFontList(const gfx::FontList& font_list) {
    label()->SetFontList(font_list);
  }
};

BEGIN_METADATA(DontAskAgainCheckbox)
END_METADATA

// static
void WindowClosingConfirmDialogView::Show(
    BrowserWindowInterface* browser,
    base::OnceCallback<void(bool)> response_callback) {
  // The dialog eats mouse events which results in the close button
  // getting stuck in the hover state. Reset the window controls to
  // prevent this.
  BrowserView::GetBrowserViewForBrowser(browser)
      ->GetWidget()
      ->non_client_view()
      ->ResetWindowControls();

  auto* delegate =
      new WindowClosingConfirmDialogView(browser, std::move(response_callback));
  auto* widget = constrained_window::CreateBrowserModalDialogViews(
      delegate, BrowserWindow::FromBrowser(browser)->GetNativeWindow());
  for (auto* button : {delegate->GetCancelButton(), delegate->GetOkButton()}) {
    if (button) {
      button->SetCornerRadius(10);
    }
  }
  widget->Show();

  if (GetCreationCallbackForTesting()) {
    CHECK_IS_TEST();
    GetCreationCallbackForTesting().Run(delegate);
  }
}

// static
void WindowClosingConfirmDialogView::SetCreationCallbackForTesting(
    base::RepeatingCallback<void(views::DialogDelegateView*)>
        creation_callback) {
  GetCreationCallbackForTesting() = std::move(creation_callback);
}

WindowClosingConfirmDialogView::WindowClosingConfirmDialogView(
    BrowserWindowInterface* browser,
    base::OnceCallback<void(bool)> response_callback)
    : browser_(browser),
      response_callback_(std::move(response_callback)),
      prefs_(browser->GetProfile()->GetOriginalProfile()->GetPrefs()) {
  set_should_ignore_snapping(true);
  SetButtonLabel(ui::mojom::DialogButton::kOk,
                 l10n_util::GetStringUTF16(
                     IDS_WINDOW_CLOSING_CONFIRM_DLG_OK_BUTTON_LABEL));
  SetButtonLabel(ui::mojom::DialogButton::kCancel,
                 l10n_util::GetStringUTF16(
                     IDS_WINDOW_CLOSING_CONFIRM_DLG_CANCEL_BUTTON_LABEL));
  RegisterWindowClosingCallback(base::BindOnce(
      &WindowClosingConfirmDialogView::OnClosing, base::Unretained(this)));
  SetAcceptCallback(base::BindOnce(&WindowClosingConfirmDialogView::OnAccept,
                                   base::Unretained(this)));
  SetCancelCallback(base::BindOnce(&WindowClosingConfirmDialogView::OnCancel,
                                   base::Unretained(this)));

  // Raven uses the native dialog buttons and checkbox for focus and input.
  set_fixed_width(420);
  set_margins(gfx::Insets());
  SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kVertical,
      gfx::Insets::TLBR(24, 24, 18, 24), 20));

  auto* summary = AddChildView(std::make_unique<views::View>());
  auto* row = summary->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kHorizontal, gfx::Insets(), 14));
  row->set_cross_axis_alignment(views::BoxLayout::CrossAxisAlignment::kCenter);
  auto* mark = summary->AddChildView(std::make_unique<views::ImageView>(
      ui::ImageModel::FromVectorIcon(kAppMenuColorIcon, ui::kColorIcon, 32)));
  mark->SetBorder(views::CreateEmptyBorder(gfx::Insets(9)));
  mark->SetBackground(views::CreateRoundedRectBackground(0xff27243e, 14));

  auto* copy = summary->AddChildView(std::make_unique<views::View>());
  row->SetFlexForView(copy, 1);
  copy->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kVertical, gfx::Insets(), 5));
  const auto title =
      l10n_util::GetStringUTF16(IDS_WINDOW_CLOSING_CONFIRM_DLG_HEADER_LABEL);
  SetAccessibleTitle(title);
  auto* heading = copy->AddChildView(std::make_unique<views::Label>(
      title, views::Label::CustomFont{GetFont(20, gfx::Font::Weight::SEMIBOLD)}));
  heading->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  heading->SetMultiLine(true);

  // Keep the full translated sentence together, regardless of number order.
  const auto message = l10n_util::GetStringFUTF16Int(
      IDS_WINDOW_CLOSING_CONFIRM_DLG_CONTENTS_LABEL,
      browser_->GetTabStripModel()->count());
  auto* description = copy->AddChildView(std::make_unique<views::Label>(
      message, views::Label::CustomFont{GetFont(14, gfx::Font::Weight::NORMAL)}));
  description->SetEnabledColor(ui::kColorLabelForegroundSecondary);
  description->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  description->SetMultiLine(true);

  auto* preference = AddChildView(std::make_unique<views::View>());
  preference->SetBackground(views::CreateRoundedRectBackground(
      ui::kColorSubtleEmphasisBackground, 12));
  preference->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kVertical, gfx::Insets::VH(9, 12)));
  dont_ask_again_checkbox_ = preference->AddChildView(
      std::make_unique<DontAskAgainCheckbox>(l10n_util::GetStringUTF16(
          IDS_WINDOW_CLOSING_CONFIRM_DLG_DONT_ASK_AGAIN_LABEL)));
  dont_ask_again_checkbox_->SetMultiLine(true);
  dont_ask_again_checkbox_->SetFontList(GetFont(14, gfx::Font::Weight::NORMAL));
}

WindowClosingConfirmDialogView::~WindowClosingConfirmDialogView() = default;

ui::mojom::ModalType WindowClosingConfirmDialogView::GetModalType() const {
  return ui::mojom::ModalType::kWindow;
}

bool WindowClosingConfirmDialogView::ShouldShowCloseButton() const {
  return false;
}

bool WindowClosingConfirmDialogView::ShouldShowWindowTitle() const {
  return false;
}

void WindowClosingConfirmDialogView::OnAccept() {
  close_window_ = true;
}

void WindowClosingConfirmDialogView::OnCancel() {
  close_window_ = false;
}

void WindowClosingConfirmDialogView::OnClosing() {
  prefs_->SetBoolean(kEnableWindowClosingConfirm,
                     !dont_ask_again_checkbox_->GetChecked());
  // Run callback here instead of by OnAccept() or OnCancel().
  // This dialog is modal and this callback could launch another modal dialog.
  // On macOS, new modal dialog seems not launched when this callback is called
  // more earlier than this closing callback.
  std::move(response_callback_).Run(close_window_);
}

BEGIN_METADATA(WindowClosingConfirmDialogView)
END_METADATA

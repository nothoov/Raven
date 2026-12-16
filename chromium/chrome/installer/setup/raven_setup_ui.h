// Copyright 2026 Raven. Licensed under the MPL 2.0.
#ifndef RAVEN_SETUP_UI_H_
#define RAVEN_SETUP_UI_H_

#include <windows.h>
#include <commctrl.h>
#include <atomic>
#include <string>

namespace raven_setup {

enum class Phase {
  kUnpack, kInstall, kOpening, kFinished,
  kFailed, kStaged, kLaunchFailed, kUninstallFailed
};

// All visuals, keyboard navigation, scaling and accessibility come from
// Windows Common Controls v6. Only the progress dialog runs on a helper
// thread, keeping setup's COM apartment and installer locks on the main one.
class Window {
 public:
  static constexpr int kUninstall = 100;
  Window() = default;
  Window(const Window&) = delete;
  Window& operator=(const Window&) = delete;
  ~Window() { Finish(Phase::kFinished); }

  int Begin(bool maintenance) {
    if (maintenance) {
      TASKDIALOG_BUTTON options[] = {
          {IDOK, L"Reinstall and open Raven\nKeep your bookmarks, passwords and settings."},
          {kUninstall, L"Uninstall Raven\nReview your options before removing Raven."}};
      TASKDIALOGCONFIG config = Dialog();
      config.pszMainInstruction = L"Raven is already installed";
      config.dwFlags = TDF_USE_COMMAND_LINKS | TDF_ALLOW_DIALOG_CANCELLATION;
      config.dwCommonButtons = TDCBF_CANCEL_BUTTON;
      config.cButtons = 2;
      config.pButtons = options;
      config.nDefaultButton = IDOK;
      int id = IDCANCEL;
      if (FAILED(TaskDialogIndirect(&config, &id, nullptr, nullptr)))
        return IDCANCEL;
      if (id != IDOK)
        return id;
    }
    thread_ = CreateThread(nullptr, 0, Run, this, 0, nullptr);
    return IDOK;
  }

  void Update(Phase phase) { requested_ = phase; }

  void Finish(Phase phase, int error = 0) {
    if (thread_) {
      requested_ = Phase::kFinished;
      WaitForSingleObject(thread_, INFINITE);
      CloseHandle(thread_);
      thread_ = nullptr;
    }
    TASKDIALOGCONFIG config = Dialog();
    config.dwCommonButtons = TDCBF_OK_BUTTON;
    std::wstring description;
    switch (phase) {
      case Phase::kStaged:
        config.pszMainInstruction = L"Restart Raven to finish";
        description = L"Close all Raven windows and the tray player, then open Raven again to use the new files.";
        break;
      case Phase::kFailed:
        config.pszMainInstruction = L"Setup couldn't finish";
        description = L"Close Raven, check available disk space and try again.\n\nError " +
                      std::to_wstring(error) + L".";
        break;
      case Phase::kLaunchFailed:
        config.pszMainInstruction = L"Raven is installed";
        description = L"Setup couldn't open the browser. Open Raven from the Start menu or the desktop.";
        break;
      case Phase::kUninstallFailed:
        config.pszMainInstruction = L"Couldn't start uninstall";
        description = L"Reinstall Raven to repair its files, then choose Uninstall in Windows Settings.";
        break;
      default:
        return;
    }
    config.pszContent = description.c_str();
    if (FAILED(TaskDialogIndirect(&config, nullptr, nullptr, nullptr)))
      MessageBoxW(nullptr, config.pszContent, L"Raven Setup", MB_OK | MB_ICONINFORMATION);
  }

 private:
  static constexpr int kMinimize = 101;
  static TASKDIALOGCONFIG Dialog() {
    TASKDIALOGCONFIG config = {};
    config.cbSize = sizeof(config);
    config.hInstance = GetModuleHandleW(nullptr);
    config.pszWindowTitle = L"Raven Setup";
    config.pszMainIcon = MAKEINTRESOURCEW(IDI_SETUP);
    config.cxWidth = 288;
    return config;
  }

  static DWORD WINAPI Run(void* context) {
    TASKDIALOG_BUTTON minimize = {kMinimize, L"Minimize"};
    TASKDIALOGCONFIG config = Dialog();
    config.cButtons = 1;
    config.pButtons = &minimize;
    config.pszMainInstruction = L"Installing Raven";
    config.pszContent = L"Unpacking the browser files\u2026";
    config.dwFlags = TDF_SHOW_MARQUEE_PROGRESS_BAR | TDF_CALLBACK_TIMER;
    config.pfCallback = Progress;
    config.lpCallbackData = reinterpret_cast<LONG_PTR>(context);
    TaskDialogIndirect(&config, nullptr, nullptr, nullptr);
    return 0;
  }

  static HRESULT CALLBACK Progress(HWND hwnd, UINT msg, WPARAM, LPARAM, LONG_PTR data) {
    auto& window = *reinterpret_cast<Window*>(data);
    if (msg == TDN_CREATED) {
      // Once writes start, the native installer cannot cancel mid-transaction.
      SendMessageW(hwnd, TDM_SET_PROGRESS_BAR_MARQUEE, TRUE, 28);
    } else if (msg == TDN_BUTTON_CLICKED) {
      if (window.requested_.load() != Phase::kFinished) {
        ShowWindow(hwnd, SW_MINIMIZE);
        return S_FALSE;
      }
    } else if (msg == TDN_TIMER) {
      Phase next = window.requested_.load();
      if (next == Phase::kFinished) {
        SendMessageW(hwnd, TDM_CLICK_BUTTON, kMinimize, 0);
      } else if (next != window.shown_) {
        window.shown_ = next;
        const wchar_t* text = next == Phase::kInstall ?
            L"Setting up the browser and shortcuts\u2026" : L"Opening Raven\u2026";
        SendMessageW(hwnd, TDM_SET_ELEMENT_TEXT, TDE_CONTENT,
                     reinterpret_cast<LPARAM>(text));
      }
    }
    return S_OK;
  }

  HANDLE thread_ = nullptr;
  std::atomic<Phase> requested_{Phase::kUnpack};
  Phase shown_ = Phase::kUnpack;  // Progress thread only.
};
}  // namespace raven_setup
#endif

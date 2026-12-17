// Copyright 2026 Raven. Licensed under the MPL 2.0.
#ifndef RAVEN_SETUP_UI_H_
#define RAVEN_SETUP_UI_H_

#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <wrl/client.h>
#include <array>
#include <atomic>
#include <string>

namespace raven_setup {

enum class Phase {
  kUnpack, kInstall, kOpening, kFinished,
  kFailed, kStaged, kLaunchFailed, kUninstallFailed, kLocationChanged
};

// Setup clears Temp recursively. Uninstall owns Application and removes two
// empty ancestors. Never use the selected directory for any of those roles.
class InstallFolder {
 public:
  explicit InstallFolder(const std::wstring& default_parent)
      : default_parent_(default_parent), parent_(default_parent) {}
  InstallFolder(const InstallFolder&) = delete;
  InstallFolder& operator=(const InstallFolder&) = delete;
  ~InstallFolder() {
    if (lock_ != INVALID_HANDLE_VALUE)
      CloseHandle(lock_);
    // RemoveDirectory only succeeds if the directory is still empty.
    if (created_product_)
      RemoveDirectoryW(Product().c_str());
    if (created_vendor_)
      RemoveDirectoryW(Vendor().c_str());
  }

  void Select(const std::wstring& path) { parent_ = path; }
  void Reset() { parent_ = default_parent_; }
  bool IsDefault() const { return Equal(parent_, default_parent_); }
  std::wstring Target() const { return Product() + L"\\Application"; }

  // Read-only preview check. Repeat after acquiring the setup singleton.
  const wchar_t* Problem() const {
    if (Target().size() > 148)
      return L"Choose a shorter path to leave room for the browser files.";
    if (!LocalFolder(parent_))
      return L"Choose an existing folder on a local fixed drive without links.";
    if (SystemFolder(parent_) ||
        Within(parent_, Child(default_parent_, L"RavenSoftware")))
      return L"Choose a folder outside Windows, Program Files and Raven's profile.";
    if (!Missing(Vendor()) && !RegularDirectory(Vendor()))
      return L"Choose a different folder. RavenSoftware is a file or a link.";
    // A previous uninstall can leave User Data in the default product folder.
    // A custom product folder must always be new.
    if (!Missing(Product()) &&
        (!IsDefault() || !RegularDirectory(Product()) || !Missing(Target()) ||
         !Missing(Product() + L"\\Temp")))
      return L"Raven files already exist here. Choose another folder to keep them safe.";
    const auto existing = !Missing(Product()) ? Product()
                        : !Missing(Vendor()) ? Vendor() : parent_;
    HANDLE permission = CreateFileW(existing.c_str(), FILE_ADD_SUBDIRECTORY,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
        nullptr);
    if (permission == INVALID_HANDLE_VALUE)
      return L"Choose a folder where your Windows account can create folders.";
    CloseHandle(permission);
    ULARGE_INTEGER available = {};
    if (!GetDiskFreeSpaceExW(existing.c_str(), &available, nullptr, nullptr) ||
        available.QuadPart < 1024ULL * 1024 * 1024)
      return L"Choose a drive with at least 1 GB of free space.";
    return nullptr;
  }

  // The existing installer creates Temp and Application itself. Reserve
  // only their parent and keep it from being renamed during extraction.
  bool Prepare() {
    if (Problem() || lock_ != INVALID_HANDLE_VALUE)
      return false;
    if (Missing(Vendor())) {
      created_vendor_ = !!CreateDirectoryW(Vendor().c_str(), nullptr);
      if (!created_vendor_)
        return false;
    }
    if (!RegularDirectory(Vendor()))
      return false;
    if (!IsDefault() || Missing(Product())) {
      created_product_ = !!CreateDirectoryW(Product().c_str(), nullptr);
      if (!created_product_)
        return false;
    }
    lock_ = CreateFileW(Product().c_str(), FILE_READ_ATTRIBUTES | FILE_ADD_SUBDIRECTORY,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    return lock_ != INVALID_HANDLE_VALUE && LocalFolder(Product()) &&
           Missing(Target()) && Missing(Product() + L"\\Temp");
  }

 private:
  static std::wstring Child(const std::wstring& parent, const wchar_t* name) {
    return parent + (parent.ends_with(L'\\') ? L"" : L"\\") + name;
  }
  std::wstring Vendor() const { return Child(parent_, L"RavenSoftware"); }
  std::wstring Product() const { return Vendor() + L"\\Raven-Browser"; }
  static bool Equal(const std::wstring& a, const std::wstring& b) {
    return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_EQUAL;
  }
  static bool Within(const std::wstring& path, const std::wstring& root) {
    return path.size() >= root.size() && Equal(path.substr(0, root.size()), root) &&
           (path.size() == root.size() || path[root.size()] == L'\\');
  }
  static bool Missing(const std::wstring& path) {
    if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES)
      return false;
    const DWORD error = GetLastError();
    return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND;
  }
  static bool RegularDirectory(const std::wstring& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES &&
           (attributes & FILE_ATTRIBUTE_DIRECTORY) &&
           !(attributes & FILE_ATTRIBUTE_REPARSE_POINT);
  }
  static bool LocalFolder(const std::wstring& path) {
    if (path.size() < 3 || path.size() >= MAX_PATH ||
        path.substr(1, 2) != L":\\" ||
        !((path[0] >= L'A' && path[0] <= L'Z') ||
          (path[0] >= L'a' && path[0] <= L'z')) ||
        path.find_first_of(L":/*?\"<>|", 2) != std::wstring::npos ||
        path.find(L'\0') != std::wstring::npos ||
        GetDriveTypeW(path.substr(0, 3).c_str()) != DRIVE_FIXED)
      return false;
    // Reject SUBST aliases and every reparse point, including mount points.
    std::array<wchar_t, MAX_PATH> buffer = {};
    if (!QueryDosDeviceW(path.substr(0, 2).c_str(), buffer.data(), MAX_PATH) ||
        !std::wstring(buffer.data()).starts_with(L"\\Device\\"))
      return false;
    for (size_t start = 3; start < path.size();) {
      const size_t end = path.find(L'\\', start);
      const auto part = path.substr(start, end - start);
      if (part.empty() || part.ends_with(L'.') || part.ends_with(L' ') ||
          !RegularDirectory(path.substr(0, end)))
        return false;
      if (end == std::wstring::npos)
        break;
      start = end + 1;
    }
    const DWORD length = GetLongPathNameW(path.c_str(), buffer.data(), MAX_PATH);
    return length && length < MAX_PATH && Equal(path, buffer.data());
  }
  static bool SystemFolder(const std::wstring& path) {
    std::array<wchar_t, MAX_PATH> buffer = {};
    for (int id : {CSIDL_WINDOWS, CSIDL_PROGRAM_FILES, CSIDL_PROGRAM_FILESX86,
                   CSIDL_COMMON_APPDATA}) {
      if (FAILED(SHGetFolderPathW(nullptr, id | CSIDL_FLAG_DONT_VERIFY, nullptr,
                                  SHGFP_TYPE_CURRENT, buffer.data())) ||
          Within(path, buffer.data()))
        return true;
    }
    return false;
  }

  std::wstring default_parent_;
  std::wstring parent_;
  HANDLE lock_ = INVALID_HANDLE_VALUE;
  bool created_product_ = false;
  bool created_vendor_ = false;
};

// All visuals, keyboard navigation, scaling and accessibility come from
// Windows Common Controls v6. Only the progress dialog runs on a helper
// thread, keeping setup's COM apartment and installer locks on the main one.
class Window {
 public:
  static constexpr int kUninstall = 100;
  static constexpr int kBrowse = 102;
  static constexpr int kDefault = 103;
  Window() = default;
  Window(const Window&) = delete;
  Window& operator=(const Window&) = delete;
  ~Window() { Finish(Phase::kFinished); }

  // Use the main STA before the progress thread or any installer writes.
  static bool ChooseFolder(InstallFolder& folder,
                           HRESULT (*pick)(std::wstring*) = PickFolder) {
    std::wstring picker_error;
    for (;;) {
      const wchar_t* problem = folder.Problem();
      std::wstring location = PathPreview(folder.Target());
      TASKDIALOG_BUTTON actions[] = {
          {IDOK, L"Install"}, {kBrowse, L"Browse\u2026"}, {kDefault, L"Use default"}};
      TASKDIALOGCONFIG config = Dialog();
      config.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION;
      config.pszMainInstruction = L"Choose where to install Raven";
      config.pszContent = location.c_str();
      config.pszFooter = !picker_error.empty() ? picker_error.c_str() : problem
          ? problem : L"Your bookmarks and settings stay in your Windows profile.";
      config.dwCommonButtons = TDCBF_CANCEL_BUTTON;
      config.cButtons = folder.IsDefault() ? 2 : 3;
      config.pButtons = actions;
      config.nDefaultButton = problem ? kBrowse : IDOK;
      config.pfCallback = [](HWND hwnd, UINT msg, WPARAM, LPARAM, LONG_PTR bad) -> HRESULT {
        if (msg == TDN_CREATED && bad)
          SendMessageW(hwnd, TDM_ENABLE_BUTTON, IDOK, FALSE);
        return S_OK;
      };
      config.lpCallbackData = problem ? 1 : 0;
      int id = IDCANCEL;
      if (FAILED(TaskDialogIndirect(&config, &id, nullptr, nullptr)))
        return false;
      picker_error.clear();
      if (id == kDefault) {
        folder.Reset();
      } else if (id == kBrowse) {
        std::wstring selection;
        HRESULT hr = pick(&selection);
        if (hr == S_OK && !selection.empty())
          folder.Select(selection);
        else if (hr != HRESULT_FROM_WIN32(ERROR_CANCELLED))
          picker_error = L"Could not open this folder. Try Browse again.";
      } else {
        return id == IDOK && !problem;
      }
    }
  }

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
      case Phase::kLocationChanged:
        config.pszMainInstruction = L"Raven couldn't use this folder";
        description = L"Another setup may have finished or the folder changed. Run Setup again to review the install location.";
        break;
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
  // TaskDialog shortens an unbroken path in the middle, even when the
  // accessibility text is complete. Wrap at folder boundaries when possible.
  static std::wstring PathPreview(const std::wstring& path) {
    if (path.size() > MAX_PATH)
      return L"The selected path is too long.";
    std::wstring result;
    size_t line = 0;
    while (line < path.size()) {
      size_t end = line;
      size_t boundary = line;
      for (int width = 0; end < path.size() && width < 46;) {
        wchar_t ch = path[end++];
        width += ch < 128 ? 1 : 2;
        if (ch == L'\\')
          boundary = end;
        if (IS_HIGH_SURROGATE(ch) && end < path.size() &&
            IS_LOW_SURROGATE(path[end]))
          ++end;
      }
      if (end < path.size() && boundary > line)
        end = boundary;
      if (line)
        result += L"\n";
      result.append(path, line, end - line);
      line = end;
    }
    return result;
  }

  static HRESULT PickFolder(std::wstring* selection) {
    Microsoft::WRL::ComPtr<IFileOpenDialog> picker;
    HRESULT hr = CoCreateInstance(__uuidof(FileOpenDialog), nullptr,
                                  CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&picker));
    if (FAILED(hr))
      return hr;
    hr = picker->SetOptions(FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM |
                            FOS_PATHMUSTEXIST | FOS_NOCHANGEDIR | FOS_DONTADDTORECENT);
    if (FAILED(hr))
      return hr;
    picker->SetTitle(L"Choose a folder for Raven");
    hr = picker->Show(nullptr);
    if (FAILED(hr))
      return hr;
    Microsoft::WRL::ComPtr<IShellItem> folder;
    hr = picker->GetResult(&folder);
    if (FAILED(hr))
      return hr;
    PWSTR path = nullptr;
    hr = folder->GetDisplayName(SIGDN_FILESYSPATH, &path);
    if (SUCCEEDED(hr) && path)
      *selection = path;
    CoTaskMemFree(path);
    return hr;
  }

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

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

// The standalone installer runs before Raven has a profile or a resource
// bundle. Use Windows' UI language, including during a repair or uninstall.
enum class Text {
  kShortPath,
  kLocalPath,
  kAclPath,
  kProtectedPath,
  kVendorPath,
  kExistingPath,
  kWritablePath,
  kDiskSpace,
  kInstall,
  kBrowse,
  kDefaultPath,
  kChoosePath,
  kKeepProfile,
  kBrowseError,
  kReinstall,
  kUninstall,
  kAlreadyInstalled,
  kLocationChanged,
  kCheckLocation,
  kRestart,
  kClosePlayer,
  kFailed,
  kTryAgain,
  kInstalled,
  kOpenBrowser,
  kUninstallFailed,
  kRepair,
  kTitle,
  kPathTooLong,
  kSelectFolder,
  kMinimize,
  kInstalling,
  kUnpacking,
  kConfiguring,
  kOpening
};

inline const wchar_t* Local(Text text, LANGID language = GetThreadUILanguage()) {
  const auto choose = [language](const wchar_t* en, const wchar_t* de,
                                 const wchar_t* es, const wchar_t* fr,
                                 const wchar_t* ar) {
    switch (PRIMARYLANGID(language)) {
      case LANG_GERMAN: return de;
      case LANG_SPANISH: return es;
      case LANG_FRENCH: return fr;
      case LANG_ARABIC: return ar;
      default: return en;
    }
  };
  switch (text) {
    case Text::kShortPath:
      return choose(
          L"Choose a shorter path to leave room for the browser files.",
          L"Wähle einen kürzeren Pfad für die Browserdateien.",
          L"Elige una ruta más corta para los archivos del navegador.",
          L"Choisissez un chemin plus court pour les fichiers du navigateur.",
          L"اختر مسارًا أقصر لملفات المتصفح.");
    case Text::kLocalPath:
      return choose(
          L"Choose an existing folder on a local fixed drive without links.",
          L"Wähle einen vorhandenen Ordner auf einem lokalen Festplattenlaufwerk ohne Verknüpfungen.",
          L"Elige una carpeta existente sin enlaces en una unidad fija local.",
          L"Choisissez un dossier existant sans liens sur un disque local fixe.",
          L"اختر مجلدًا موجودًا بلا روابط على قرص محلي ثابت.");
    case Text::kAclPath:
      return choose(
          L"Choose a drive with Windows file permissions, such as NTFS.",
          L"Wähle ein Laufwerk mit Windows-Dateiberechtigungen, etwa NTFS.",
          L"Elige una unidad con permisos de archivo de Windows, como NTFS.",
          L"Choisissez un disque qui prend en charge les autorisations de fichiers Windows, comme NTFS.",
          L"اختر قرصًا يدعم أذونات ملفات Windows، مثل NTFS.");
    case Text::kProtectedPath:
      return choose(
          L"Choose a folder outside Windows, Program Files and Raven's profile.",
          L"Wähle einen Ordner außerhalb von Windows, Programme und deinem Raven-Profil.",
          L"Elige una carpeta fuera de Windows, Archivos de programa y el perfil de Raven.",
          L"Choisissez un dossier hors de Windows, de Program Files et du profil Raven.",
          L"اختر مجلدًا خارج مجلدات Windows وProgram Files وملف Raven الشخصي.");
    case Text::kVendorPath:
      return choose(
          L"Choose a different folder. RavenSoftware is a file or a link.",
          L"Wähle einen anderen Ordner. RavenSoftware ist eine Datei oder eine Verknüpfung.",
          L"Elige otra carpeta. RavenSoftware es un archivo o un enlace.",
          L"Choisissez un autre dossier. RavenSoftware est un fichier ou un lien.",
          L"اختر مجلدًا آخر. RavenSoftware ملف أو رابط.");
    case Text::kExistingPath:
      return choose(
          L"Raven files already exist here. Choose another folder to keep them safe.",
          L"Hier gibt es bereits Raven-Dateien. Wähle zu ihrem Schutz einen anderen Ordner.",
          L"Aquí ya hay archivos de Raven. Elige otra carpeta para protegerlos.",
          L"Ce dossier contient déjà des fichiers Raven. Choisissez-en un autre pour les protéger.",
          L"توجد ملفات Raven هنا بالفعل. اختر مجلدًا آخر لحمايتها.");
    case Text::kWritablePath:
      return choose(
          L"Choose a folder where your Windows account can create folders.",
          L"Wähle einen Ordner, in dem dein Windows-Konto Ordner erstellen darf.",
          L"Elige una carpeta donde tu cuenta de Windows pueda crear carpetas.",
          L"Choisissez un dossier dans lequel votre compte Windows peut créer des dossiers.",
          L"اختر مجلدًا يمكن لحساب Windows إنشاء مجلدات فيه.");
    case Text::kDiskSpace:
      return choose(
          L"Choose a drive with at least 1 GB of free space.",
          L"Wähle ein Laufwerk mit mindestens 1 GB freiem Speicher.",
          L"Elige una unidad con al menos 1 GB de espacio libre.",
          L"Choisissez un disque avec au moins 1 Go d’espace libre.",
          L"اختر قرصًا فيه مساحة خالية لا تقل عن 1 غيغابايت.");
    case Text::kInstall:
      return choose(
          L"Install",
          L"Installieren",
          L"Instalar",
          L"Installer",
          L"تثبيت");
    case Text::kBrowse:
      return choose(
          L"Browse…",
          L"Durchsuchen…",
          L"Examinar…",
          L"Parcourir…",
          L"استعراض…");
    case Text::kDefaultPath:
      return choose(
          L"Use default",
          L"Standardpfad",
          L"Predeterminada",
          L"Par défaut",
          L"استخدام الافتراضي");
    case Text::kChoosePath:
      return choose(
          L"Choose where to install Raven",
          L"Installationsort für Raven wählen",
          L"Elige dónde instalar Raven",
          L"Choisissez où installer Raven",
          L"اختر مكان تثبيت Raven");
    case Text::kKeepProfile:
      return choose(
          L"Your bookmarks and settings stay in your Windows profile.",
          L"Deine Lesezeichen und Einstellungen bleiben in deinem Windows-Profil.",
          L"Tus marcadores y ajustes se conservan en tu perfil de Windows.",
          L"Vos favoris et paramètres restent dans votre profil Windows.",
          L"تبقى الإشارات المرجعية والإعدادات في ملفك الشخصي على Windows.");
    case Text::kBrowseError:
      return choose(
          L"Could not open this folder. Try Browse again.",
          L"Dieser Ordner lässt sich nicht öffnen. Versuche es erneut mit „Durchsuchen“.",
          L"No se pudo abrir la carpeta. Vuelve a pulsar «Examinar».",
          L"Impossible d’ouvrir ce dossier. Réessayez avec « Parcourir ».",
          L"تعذّر فتح المجلد. جرّب «استعراض» مجددًا.");
    case Text::kReinstall:
      return choose(
          L"Reinstall and open Raven\nKeep your bookmarks, passwords and settings.",
          L"Raven neu installieren und öffnen\nDeine Lesezeichen, Passwörter und Einstellungen bleiben erhalten.",
          L"Reinstalar y abrir Raven\nConserva tus marcadores, contraseñas y ajustes.",
          L"Réinstaller et ouvrir Raven\nConservez vos favoris, mots de passe et paramètres.",
          L"إعادة تثبيت Raven وفتحه\nاحتفظ بالإشارات المرجعية وكلمات المرور والإعدادات.");
    case Text::kUninstall:
      return choose(
          L"Uninstall Raven\nReview your options before removing Raven.",
          L"Raven deinstallieren\nÜberprüfe vor dem Entfernen deine Optionen.",
          L"Desinstalar Raven\nRevisa tus opciones antes de eliminar Raven.",
          L"Désinstaller Raven\nVérifiez vos options avant de supprimer Raven.",
          L"إلغاء تثبيت Raven\nراجع خياراتك قبل إزالة Raven.");
    case Text::kAlreadyInstalled:
      return choose(
          L"Raven is already installed",
          L"Raven ist bereits installiert",
          L"Raven ya está instalado",
          L"Raven est déjà installé",
          L"Raven مثبّت بالفعل");
    case Text::kLocationChanged:
      return choose(
          L"Raven couldn't use this folder",
          L"Raven kann diesen Ordner nicht verwenden",
          L"Raven no pudo usar esta carpeta",
          L"Raven n’a pas pu utiliser ce dossier",
          L"تعذّر على Raven استخدام هذا المجلد");
    case Text::kCheckLocation:
      return choose(
          L"Another setup may have finished or the folder changed. Run Setup again to review the install location.",
          L"Eine andere Installation wurde eventuell abgeschlossen oder der Ordner geändert. Starte das Setup erneut und überprüfe den Installationsort.",
          L"Es posible que haya terminado otra instalación o que la carpeta haya cambiado. Vuelve a ejecutar el instalador y revisa la ubicación.",
          L"Une autre installation a pu se terminer ou le dossier a changé. Relancez le programme d’installation pour vérifier l’emplacement.",
          L"ربما اكتمل تثبيت آخر أو تغيّر المجلد. شغّل برنامج التثبيت مجددًا لمراجعة المكان.");
    case Text::kRestart:
      return choose(
          L"Restart Raven to finish",
          L"Starte Raven zum Abschließen neu",
          L"Reinicia Raven para terminar",
          L"Redémarrez Raven pour terminer",
          L"أعد تشغيل Raven للإنهاء");
    case Text::kClosePlayer:
      return choose(
          L"Close all Raven windows and the tray player, then open Raven again to use the new files.",
          L"Schließe alle Raven-Fenster und den Player im Infobereich. Öffne Raven danach erneut, um die neuen Dateien zu verwenden.",
          L"Cierra todas las ventanas de Raven y el reproductor de la bandeja del sistema. Vuelve a abrir Raven para usar los archivos nuevos.",
          L"Fermez toutes les fenêtres Raven et le lecteur de la zone de notification, puis rouvrez Raven pour utiliser les nouveaux fichiers.",
          L"أغلق جميع نوافذ Raven والمشغل في منطقة الإعلام، ثم افتح Raven مجددًا لاستخدام الملفات الجديدة.");
    case Text::kFailed:
      return choose(
          L"Setup couldn't finish",
          L"Installation nicht abgeschlossen",
          L"No se pudo completar la instalación",
          L"Installation inachevée",
          L"تعذّر إكمال التثبيت");
    case Text::kTryAgain:
      return choose(
          L"Close Raven, check available disk space and try again.\n\nError ",
          L"Schließe Raven, prüfe den freien Speicherplatz und versuche es erneut.\n\nFehler ",
          L"Cierra Raven, comprueba el espacio disponible en disco y vuelve a intentarlo.\n\nError ",
          L"Fermez Raven, vérifiez l’espace disque disponible et réessayez.\n\nErreur ",
          L"أغلق Raven وتحقّق من مساحة القرص المتاحة ثم أعد المحاولة.\n\nخطأ ");
    case Text::kInstalled:
      return choose(
          L"Raven is installed",
          L"Raven ist installiert",
          L"Raven está instalado",
          L"Raven est installé",
          L"تم تثبيت Raven");
    case Text::kOpenBrowser:
      return choose(
          L"Setup couldn't open the browser. Open Raven from the Start menu or the desktop.",
          L"Setup konnte den Browser nicht öffnen. Öffne Raven über das Startmenü oder den Desktop.",
          L"El instalador no pudo abrir el navegador. Abre Raven desde el menú Inicio o el escritorio.",
          L"Impossible d’ouvrir le navigateur. Ouvrez Raven depuis le menu Démarrer ou le Bureau.",
          L"تعذّر فتح المتصفح. افتح Raven من قائمة ابدأ أو سطح المكتب.");
    case Text::kUninstallFailed:
      return choose(
          L"Couldn't start uninstall",
          L"Deinstallation konnte nicht gestartet werden",
          L"No se pudo iniciar la desinstalación",
          L"Impossible de lancer la désinstallation",
          L"تعذّر بدء إلغاء التثبيت");
    case Text::kRepair:
      return choose(
          L"Reinstall Raven to repair its files, then choose Uninstall in Windows Settings.",
          L"Installiere Raven erneut, um die Dateien zu reparieren. Wähle dann in den Windows-Einstellungen „Deinstallieren“.",
          L"Reinstala Raven para reparar sus archivos y selecciona Desinstalar en Configuración de Windows.",
          L"Réinstallez Raven pour réparer ses fichiers, puis choisissez Désinstaller dans les paramètres Windows.",
          L"أعد تثبيت Raven لإصلاح ملفاته، ثم اختر إلغاء التثبيت من إعدادات Windows.");
    case Text::kTitle:
      return choose(
          L"Raven Setup",
          L"Raven-Setup",
          L"Instalador de Raven",
          L"Installation de Raven",
          L"تثبيت Raven");
    case Text::kPathTooLong:
      return choose(
          L"The selected path is too long.",
          L"Der ausgewählte Pfad ist zu lang.",
          L"La ruta seleccionada es demasiado larga.",
          L"Le chemin choisi est trop long.",
          L"المسار المحدّد طويل جدًا.");
    case Text::kSelectFolder:
      return choose(
          L"Choose a folder for Raven",
          L"Ordner für Raven wählen",
          L"Elige una carpeta para Raven",
          L"Choisissez un dossier pour Raven",
          L"اختر مجلدًا لتثبيت Raven");
    case Text::kMinimize:
      return choose(
          L"Minimize",
          L"Minimieren",
          L"Minimizar",
          L"Réduire",
          L"تصغير");
    case Text::kInstalling:
      return choose(
          L"Installing Raven",
          L"Raven wird installiert",
          L"Instalando Raven",
          L"Installation de Raven",
          L"جارٍ تثبيت Raven");
    case Text::kUnpacking:
      return choose(
          L"Unpacking the browser files…",
          L"Browserdateien werden entpackt…",
          L"Descomprimiendo los archivos del navegador…",
          L"Décompression des fichiers du navigateur…",
          L"جارٍ فك ضغط ملفات المتصفح…");
    case Text::kConfiguring:
      return choose(
          L"Setting up the browser and shortcuts…",
          L"Browser und Verknüpfungen werden eingerichtet…",
          L"Configurando el navegador y los accesos directos…",
          L"Configuration du navigateur et des raccourcis…",
          L"جارٍ إعداد المتصفح والاختصارات…");
    case Text::kOpening:
      return choose(
          L"Opening Raven…",
          L"Raven wird geöffnet…",
          L"Abriendo Raven…",
          L"Ouverture de Raven…",
          L"جارٍ فتح Raven…");
  }
  return L"";
}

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
      return Local(Text::kShortPath);
    if (!LocalFolder(parent_))
      return Local(Text::kLocalPath);
    std::array<wchar_t, MAX_PATH> volume{};
    DWORD filesystem_flags = 0;
    if (!GetVolumePathNameW(parent_.c_str(), volume.data(), MAX_PATH) ||
        !GetVolumeInformationW(volume.data(), nullptr, 0, nullptr, nullptr,
                               &filesystem_flags, nullptr, 0) ||
        !(filesystem_flags & FILE_PERSISTENT_ACLS))
      return Local(Text::kAclPath);
    if (SystemFolder(parent_) ||
        Within(parent_, Child(default_parent_, L"RavenSoftware")))
      return Local(Text::kProtectedPath);
    if (!Missing(Vendor()) && !RegularDirectory(Vendor()))
      return Local(Text::kVendorPath);
    // A previous uninstall can leave User Data in the default product folder.
    // A custom product folder must always be new.
    if (!Missing(Product()) &&
        (!IsDefault() || !RegularDirectory(Product()) || !Missing(Target()) ||
         !Missing(Product() + L"\\Temp")))
      return Local(Text::kExistingPath);
    const auto existing = !Missing(Product()) ? Product()
                        : !Missing(Vendor()) ? Vendor() : parent_;
    HANDLE permission = CreateFileW(existing.c_str(), FILE_ADD_SUBDIRECTORY,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
        nullptr);
    if (permission == INVALID_HANDLE_VALUE)
      return Local(Text::kWritablePath);
    CloseHandle(permission);
    ULARGE_INTEGER available = {};
    if (!GetDiskFreeSpaceExW(existing.c_str(), &available, nullptr, nullptr) ||
        available.QuadPart < 1024ULL * 1024 * 1024)
      return Local(Text::kDiskSpace);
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
          {IDOK, Local(Text::kInstall)}, {kBrowse, Local(Text::kBrowse)}, {kDefault, Local(Text::kDefaultPath)}};
      TASKDIALOGCONFIG config = Dialog();
      config.dwFlags |= TDF_ALLOW_DIALOG_CANCELLATION;
      config.pszMainInstruction = Local(Text::kChoosePath);
      config.pszContent = location.c_str();
      config.pszFooter = !picker_error.empty() ? picker_error.c_str() : problem
          ? problem : Local(Text::kKeepProfile);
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
          picker_error = Local(Text::kBrowseError);
      } else {
        return id == IDOK && !problem;
      }
    }
  }

  int Begin(bool maintenance) {
    if (maintenance) {
      TASKDIALOG_BUTTON options[] = {
          {IDOK, Local(Text::kReinstall)},
          {kUninstall, Local(Text::kUninstall)}};
      TASKDIALOGCONFIG config = Dialog();
      config.pszMainInstruction = Local(Text::kAlreadyInstalled);
      config.dwFlags |= TDF_USE_COMMAND_LINKS | TDF_ALLOW_DIALOG_CANCELLATION;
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
        config.pszMainInstruction = Local(Text::kLocationChanged);
        description = Local(Text::kCheckLocation);
        break;
      case Phase::kStaged:
        config.pszMainInstruction = Local(Text::kRestart);
        description = Local(Text::kClosePlayer);
        break;
      case Phase::kFailed:
        config.pszMainInstruction = Local(Text::kFailed);
        description = Local(Text::kTryAgain) +
                      std::to_wstring(error) + L".";
        break;
      case Phase::kLaunchFailed:
        config.pszMainInstruction = Local(Text::kInstalled);
        description = Local(Text::kOpenBrowser);
        break;
      case Phase::kUninstallFailed:
        config.pszMainInstruction = Local(Text::kUninstallFailed);
        description = Local(Text::kRepair);
        break;
      default:
        return;
    }
    config.pszContent = description.c_str();
    if (FAILED(TaskDialogIndirect(&config, nullptr, nullptr, nullptr)))
      MessageBoxW(nullptr, config.pszContent, Local(Text::kTitle), MB_OK | MB_ICONINFORMATION);
  }

 private:
  // TaskDialog shortens an unbroken path in the middle, even when the
  // accessibility text is complete. Wrap at folder boundaries when possible.
  static std::wstring PathPreview(const std::wstring& path) {
    if (path.size() > MAX_PATH)
      return Local(Text::kPathTooLong);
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
    picker->SetTitle(Local(Text::kSelectFolder));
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
    config.pszWindowTitle = Local(Text::kTitle);
    config.pszMainIcon = MAKEINTRESOURCEW(IDI_SETUP);
    if (PRIMARYLANGID(GetThreadUILanguage()) == LANG_ARABIC)
      config.dwFlags = TDF_RTL_LAYOUT;
    config.cxWidth = PRIMARYLANGID(GetThreadUILanguage()) == LANG_ENGLISH ? 288 : 320;
    return config;
  }

  static DWORD WINAPI Run(void* context) {
    TASKDIALOG_BUTTON minimize = {kMinimize, Local(Text::kMinimize)};
    TASKDIALOGCONFIG config = Dialog();
    config.cButtons = 1;
    config.pButtons = &minimize;
    config.pszMainInstruction = Local(Text::kInstalling);
    config.pszContent = Local(Text::kUnpacking);
    config.dwFlags |= TDF_SHOW_MARQUEE_PROGRESS_BAR | TDF_CALLBACK_TIMER;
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
            Local(Text::kConfiguring) : Local(Text::kOpening);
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

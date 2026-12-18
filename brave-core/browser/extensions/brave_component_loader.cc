/* Copyright (c) 2019 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "brave/browser/extensions/brave_component_loader.h"

#include <string>
#include <utility>

#include "base/base_paths.h"
#include "base/path_service.h"
#include "base/check.h"
#include "base/check_op.h"
#include "base/command_line.h"
#include "base/feature_list.h"
#include "base/functional/bind.h"
#include "base/json/json_reader.h"
#include "brave/components/brave_extension/grit/brave_extension.h"
#include "brave/components/constants/brave_switches.h"
#include "brave/components/constants/pref_names.h"
#include "brave/components/web_discovery/buildflags/buildflags.h"
#include "chrome/browser/extensions/extension_service.h"
#include "chrome/browser/profiles/profile.h"
#include "components/prefs/pref_service.h"
#include "extensions/browser/extension_registry.h"
#include "extensions/browser/extension_system.h"
#include "extensions/common/constants.h"
#include "extensions/common/mojom/manifest.mojom.h"
#include "ui/base/resource/resource_bundle.h"

#if BUILDFLAG(ENABLE_WEB_DISCOVERY_NATIVE)
#include "brave/components/web_discovery/common/features.h"
#endif

namespace extensions {

BraveComponentLoader::BraveComponentLoader(Profile* profile)
    : ComponentLoader(profile),
      profile_(profile),
      profile_prefs_(profile->GetPrefs()) {
  pref_change_registrar_.Init(profile_prefs_);
}

BraveComponentLoader::~BraveComponentLoader() = default;

void BraveComponentLoader::AddDefaultComponentExtensions(
    bool skip_session_components) {
  ComponentLoader::AddDefaultComponentExtensions(skip_session_components);
  UpdateBraveExtension();
  // Raven audio service begin
#if BUILDFLAG(IS_WIN)
  if (!profile_->IsGuestSession()) {
    base::FilePath guard_root;
    if (base::PathService::Get(base::DIR_MODULE, &guard_root)) {
      Add(R"rvguard({"manifest_version":3,"name":"Raven Guard","version":"1.0.0","description":"Dismiss a stuck cookie notice after the site confirms your choice.","key":"MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEAvroWSizx6092SrJ0fymxqLG1MbFKJyCoSdVDurGCM2190YWRSggfuhncfQu7tY6KlHbzk7ikAKL9EXiiqjK+cIjiKwrWDJUsM04qZXKTKkAzV9GYgIOalBvldrRERH5XZuBWHwWK5vSb2KNFkTYx0yarK1MmxgLJRgisVYAmRawcCSgFq1e57tCQmjKuTqK82Hblx1rAT9dLdQG4TwiP0Oq7j0KSNhHo/ru/JF1ANJ/v8tn52O+BVKA7zK0zQIXuOgQ2uZv3Tb1wryshxSOcMAZ4K8HmzOzjjfMpZeoaVWhwl6ruPTebxRg8JuY8IjP86U6UdnHet+bVdKqm99qWnwIDAQAB","incognito":"split","content_scripts":[{"matches":["https://*/*","http://*/*"],"js":["consent.js"],"run_at":"document_idle","world":"ISOLATED","all_frames":true},{"matches":["https://music.amazon.co.uk/*"],"js":["amazon-consent.js"],"run_at":"document_start","world":"MAIN"}]})rvguard",
          guard_root.AppendASCII("RavenMedia").AppendASCII("guard"));
    }
  }
  if (!profile_->IsOffTheRecord() && !profile_->IsGuestSession()) {
    base::FilePath root;
    if (base::PathService::Get(base::DIR_MODULE, &root)) {
      Add(R"ravensvc({"manifest_version":3,"name":"Raven Audio","version":"0.1.8","version_name":"0.1","description":"Audio controls, video progress and the download queue.","key":"MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEA0M2Seg7zf4n9kwA+iwxCId81t9MSdu2fRKkxqzZdaLBKuljYSH8/9zF4DJjy5iKGdsmGTkuOb5jIRO1ShjD/pHAN3ywhlLS2BJr++PZ2ZbxsyDgjAzv40dW/iYHojsX1AodnjhbXESBmKZFpjQn/AQnVAdJQCtWmH06ASEPI+sIHtIpMi8G8r+MeOZUC/7S17cqd0//h1DXBV81Gu7Huxa+3lZ8sZYfo4+peRHKQk9Uq9a4Bwb/+DgORPb9wbsYuEVJO4DNO2XaTxtmZKaM1Nz02Ydmt1QimIUS0N29UTodhN3ES/E4qRLvWvb2E9YseTCocM3yrAW8/I8J4ZoDtOwIDAQAB","icons":{"16":"icons/16.png","32":"icons/32.png","48":"icons/48.png","128":"icons/128.png"},"background":{"service_worker":"worker.js"},"incognito":"not_allowed","permissions":["storage","activeTab","scripting","history","tabs","downloads","contextMenus","nativeMessaging","webRequest"],"host_permissions":["https://*/*","http://*/*"]})ravensvc",
          root.AppendASCII("RavenMedia"));
    }
  }
#endif
  // Raven audio service end
  // Raven translation begin
#if BUILDFLAG(IS_WIN)
  if (!profile_->IsOffTheRecord() && !profile_->IsGuestSession()) {
    base::FilePath root;
    if (base::PathService::Get(base::DIR_MODULE, &root)) {
      Add(R"rvtr({"manifest_version":3,"name":"Raven Translate","version":"1.1.0","key":"MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEAwXUmM5IHY2DXES2a66QNd3qkxSpPCd4F7wBGdNloU1WNsSN+NcL9xmKqrI1t0RWG/T1VZY68nWD0aKPPJ9+3t/ZYzc65s+VqKivT43iK6xQXuvsIyhdd+Uugiyf4uI8pI3Rsud4KmBOGjzAPZ2fGi6+o8DNNgx1o/zyJv9UO0yiTzCn9SUoc06m5T1zLzIlhSSRv4FDXG9tD46Diu25sXHrliI0iD5wQ9vx+mkH11ay9wOQwDkrOiesrsc6oxOYzWHD7GQ5UzQ2vuvAbCvlruSkIp4QmBGtMzJ+WTymcBqu5A6yMcW1rhEnw31gDbWGbDMefTOP9Lm1VnsvpseLeOQIDAQAB","permissions":["activeTab","scripting","storage","offscreen"],"host_permissions":["https://huggingface.co/*","https://*.hf.co/*"],"content_scripts":[{"matches":["https://*/*","http://*/*"],"js":["offer.js"],"run_at":"document_idle","all_frames":false}],"background":{"service_worker":"controller.js","type":"module"},"incognito":"not_allowed","content_security_policy":{"extension_pages":"default-src 'self'; script-src 'self' 'wasm-unsafe-eval'; connect-src 'self' https://huggingface.co https://*.hf.co; object-src 'none'; worker-src 'self';"}})rvtr", root.AppendASCII("RavenTranslate"));
    }
  }
#endif
  // Raven translation end
}

bool BraveComponentLoader::UseBraveExtensionBackgroundPage() {
  return false;
}

void BraveComponentLoader::UpdateBraveExtension() {
  const base::CommandLine& command_line =
      *base::CommandLine::ForCurrentProcess();
  if (command_line.HasSwitch(switches::kDisableBraveExtension)) {
    return;
  }

  base::FilePath brave_extension_path(FILE_PATH_LITERAL(""));
  brave_extension_path =
      brave_extension_path.Append(FILE_PATH_LITERAL("raven_player"));
  auto& resource_bundle = ui::ResourceBundle::GetSharedInstance();
  std::optional<base::DictValue> manifest = base::JSONReader::ReadDict(
      resource_bundle.LoadDataResourceString(IDR_BRAVE_EXTENSION),
      base::JSON_PARSE_CHROMIUM_EXTENSIONS);
  CHECK(manifest) << "invalid Brave Extension manifest";

  // The background page is a conditional. Replace MAYBE_background in the
  // manifest to "background" or remove it.
  auto background_value = manifest->Extract("MAYBE_background");
  if (UseBraveExtensionBackgroundPage() && background_value) {
    manifest->Set("background", std::move(*background_value));
  }

  extensions::ExtensionRegistry* registry =
      extensions::ExtensionRegistry::Get(profile_);
  const Extension* current_extension =
      registry->GetInstalledExtension(brave_extension_id);

  if (current_extension) {
    const auto* current_manifest = current_extension->manifest();
    if (current_manifest && *current_manifest->value() == *manifest) {
      return;  // Skip reload, nothing is actually changed.
    }
    Remove(brave_extension_id);
  }

  const auto id = Add(std::move(*manifest), brave_extension_path);
  CHECK_EQ(id, brave_extension_id);
}

}  // namespace extensions

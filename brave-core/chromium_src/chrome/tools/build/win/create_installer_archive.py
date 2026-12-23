# Copyright (c) 2023 The Brave Authors. All rights reserved.
# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this file,
# You can obtain one at https://mozilla.org/MPL/2.0/.


import os
import re
import shutil
import subprocess

from os.path import join

import override_utils

from brave_chromium_utils import get_src_dir
from sign_binaries import sign_binaries


@override_utils.override_function(globals())
def CopyAllFilesToStagingDir(
    original_function,
    config,
    distribution,
    staging_dir,
    build_dir,
    enable_hidpi,
    include_snapshotblob,
    include_dxc,
    component_build,
    component_ffmpeg_build,
    verbose,
):
    original_function(
        config,
        distribution,
        staging_dir,
        build_dir,
        enable_hidpi,
        include_snapshotblob,
        include_dxc,
        component_build,
        component_ffmpeg_build,
        verbose,
    )
    # Begin Raven Guard packaging staging
    import hashlib

    guard_dir = config.get('GENERAL', 'raven.dll').replace('\\', os.sep)
    guard_files = {
        'RavenMedia/MEDIA-NOTICES.txt': 'b0d9d0ea9199f9b0d8cbf262a19da069ca89ddfb4cd1b92f5528cbc09a3c3e5f',
        'RavenMedia/RavenMedia.exe': '739a32108085a26d53261aaf538829a45c88a814889c4188e19f9e13d8cd4dd5',
        'RavenMedia/RavenQuickSave.exe': 'cce2129634a8043e60975b13db5404ced52c13e03bb0fcfdfcc23f08f91eb107',
        'RavenMedia/guard/amazon-consent.js': 'c35a0029240c64df341f52f33e94116c595e4a525e7bc93c34e5dcad56923f2c',
        'RavenMedia/guard/audio.js': '9e0efb69349816fe3e6315f15448d5475b99bf377b97365f6af8484c010249b7',
        'RavenMedia/guard/consent.js': '28e28acd64a10ee917040d24e633204722e2033bab7a43fac41dd593ec9cb7a0',
        'RavenMedia/guard/manifest.json': '2824971e6ccc1012772b5acd7f3f057727c550f0683b252894f9b22ce3543ac5',
        'RavenMedia/guard/picker.js': '8a64f5de628df91b66ab0e9e146bb83d8bdb446a43ec0e86fc902bcd8f88f06b',
        'RavenMedia/guard/player.js': '09903bf0763493b8fda64336ae5b426b6c03ed0263fa74d512295bd166168f78',
        'RavenMedia/guard/popup.css': '661343bec392d4041631aa797935f4b14fb9f945879560b3ff4c802b9dedfd7f',
        'RavenMedia/guard/popup.html': '908d35ba1963bddb71cf3e6f8d0460308dbd3c3c3240e9aac7be6548d21a57fd',
        'RavenMedia/guard/popup.js': 'b5cdeab67b47e51c8fa8941127d606ea68e2e9b8bf363038452ade8dd41b3c39',
        'RavenMedia/icons/128.png': 'e422016ac1012f6d993b335603f574baa44066a94976e06993ed0df05fda3757',
        'RavenMedia/icons/16.png': 'a745b9f6a375bddbdbb5a3edb03f962895adc2279501424f4a9d560b38b4684a',
        'RavenMedia/icons/32.png': '7ff574195e16ece08a1ba3f436fcf60bd588f852c6f3b02280d0cca816ede429',
        'RavenMedia/icons/48.png': '78e1ca5d6e5f68a2dfe1da2e2a3c6b0b28f9e5bb38456dd5567696bb0746aeb6',
        'RavenMedia/icons/audio-16.png': 'b50183d8563320db773941200e9aa0281b0d9569d8b869df628607fac237c98f',
        'RavenMedia/icons/audio-32.png': '19730fda5f7335f8aab9cb32d50d168c18750cb5bc4960b4b4da78b747505e12',
        'RavenMedia/icons/audio-48.png': '166974a9058d29fc92b90c6848c7b351925159b915c72a8400e730e51486b111',
        'RavenMedia/manifest.json': '86fae692d0c9c26564bcf7070591c65c5810cf12ff168d5ae6bd8d93efaab8a9',
        'RavenMedia/media/discovery.js': '8599af3b51bd5dad8c9e64318be83f341462646bc5048adb91a158f320c01bbf',
        'RavenMedia/media/hls.js': '439bdc16b4c35d08f9419100651bddb6dc224434b940ad6d833fcf02915401f0',
        'RavenMedia/media/quick.js': 'ce9c50da4c0b5c9f4e24aacf9cdab0dde9b3230477897bcdaa82ecaa566624b3',
        'RavenMedia/media/tab.js': '53b81c1189740d084224c9c04fa39525530760399dfd7b47ad33257e8a5cff46',
        'RavenMedia/media/worker.js': '74e171ff6ebdd5e1150bd10f9943ad7db1fd6c245aeed510428a77293013ddd4',
        'RavenMedia/org.raven.media.json': '48af6000e8dad1260ccecd797e13ff84a3b4f20d361bd29ad3ee779a186c6bce',
        'RavenMedia/org.raven.quicksave.json': 'b434b5dd499a7427e5b728fdb5e3d9aec0b06abe0b30e390836c1be3d09c85d6',
        'RavenMedia/queue/index.html': '826810ec3c1b186f705b2820a85207e66208cbb22a906341c02feed8e639225c',
        'RavenMedia/queue/queue.css': '5554d03483d345e19d336598c1138e854ef077ab9d1798144df263af13e46854',
        'RavenMedia/queue/queue.js': 'af7f7988943309d457d15344c962fa5b7070760e300770645049aa5f4fb6eaf8',
        'RavenMedia/queue/transfers.js': '6311e13434aad9bed7d1b93ea385e3226377be3eec9c2c8d4468f0dbfe1d7529',
        'RavenMedia/queue/worker.js': 'c02710a31fdf00913d3d9576f18cf3b07c60b72199a4396ee01014c9924c1eef',
        'RavenMedia/resume/video.js': '0aa939b91249becec3bec0784de3813f1fb8934a7e0b6326c01adf97e966e8d9',
        'RavenMedia/resume/worker.js': '48f416bec00dc42835997ef279fadf27e058cff47532502a1133558d32513c33',
        'RavenMedia/worker.js': '9b323e45944dc7303b6c16ce81b99efa0c3b1f0ce9c4fab46ea349034290019b',
        'RavenTranslate/controller.js': 'a297df6918d9094c8f91d85c8dc919658fe4c86051bf7ad070cad6afbee6ba86',
        'RavenTranslate/engine/LICENSE.txt': '3f3d9e0024b1921b067d6f7f88deb4a60cbe7a78e76c64e3f1d7fc3b779b9d04',
        'RavenTranslate/engine/NOTICE.txt': '3c9fdb12e2007016f02ac1c2e637c27509e6344ec2f6f2270219667f9187e78f',
        'RavenTranslate/engine/bergamot-translator-worker.js': '748b2418418a2ffc6e70721aeb10098d8e6fb589ea156b91f4ae8bc3490d8f7a',
        'RavenTranslate/engine/bergamot-translator-worker.wasm': '95a2b58dd6773bf1b3f345d71f9149928b9f75f4ec9c9064c0b3e42c298671b2',
        'RavenTranslate/engine/index.js': 'e987bf1596e6c5e82ad1380571a79b6449ebab88068cf34a81ee6832f11095cb',
        'RavenTranslate/engine/registry.js': 'ff2b2adc9138dbff8f32b2dacec784ed7bf1001a593ad9bf12485e0786e38384',
        'RavenTranslate/engine/worker.js': '94d178cb2201e40e68841c4f286e85e56f2a5ee5e3cc256aeda559633d09128d',
        'RavenTranslate/language.js': 'a81826d3d4e43eff992ab428e72b3bafb9916e0731c7efb59cb22098cad8752e',
        'RavenTranslate/manifest.json': '5dc013e9fdb374a5ff064f01dab8b6d0704d2f5ab3ccb00a3d73d44ec92fa686',
        'RavenTranslate/offer.js': '1e90fc2e0e226b63df698d125da75fbc03e01018c30297f86cf06be88654a435',
        'RavenTranslate/page.js': 'f853250efa9569e14365d6229242edbb44b5755a8dc06fe48de3c8521f886082',
        'RavenTranslate/popup.css': '290830a5de0ddd51edf045e5899252718251d3d6cd500687d28de4aa78d42aff',
        'RavenTranslate/popup.html': 'c13277fbb5134ea5d46be0921c577e21a60ff1b33ef8de763f4c9584d12d9cd1',
        'RavenTranslate/popup.js': '26a8375b5d04360fce2a03d36f0eb9acaec01b93a37dae74274bfe82e470c20e',
        'RavenTranslate/translate.html': '4fc6c6c13fd1fbf3b6c37ce6db797938071e1f4f639f9c0cfc6cd459589a1771',
        'RavenTranslate/translate.js': 'a1888e2dc05b8c6010b8770c74814efe6c876c84fbc4d3399087ccaee7dd37d2',
        'abpgbgfjeilgidgbehnjbbompbcimfjl/list.txt': 'e73339842f290fa3f06b9b16682cbf42d70e4cdfaed452247a046940ec7da655',
        'abpgbgfjeilgidgbehnjbbompbcimfjl/manifest.json': '67f9ae02c8c26525d2aaf2d0c40f460df3702d589f8c5b88572671e00c95b924',
        'adcocjohghhfpidemphmcmlmhnfgikei/list.txt': '3ca59ecd0dbb7e2b57c3424f8da8ae7e56a2ba971376d6ded31aef8b9233408c',
        'adcocjohghhfpidemphmcmlmhnfgikei/manifest.json': '7018b911e62c6b1b2dbe96f29e9c10ae93d2957d801049d148535d36a8c431e4',
        'bbdbpabdgchlfdnodilcdnfhlkmggbaj/list.txt': '3587476d71f62b0eef0b0142b5c68e38962bb713fe153845d81d3fd56eaf2acc',
        'bbdbpabdgchlfdnodilcdnfhlkmggbaj/manifest.json': 'e64420250dedf689fa6b5c8ec54c1d43a492b150bc09d1739b15299de53e75b1',
        'bfpgedeaaibpoidldhjcknekahbikncb/list.txt': '736ce4bb7fc4cb470383dbca1c8f8b254e3fee72e9be34dc4b31e6a39239affb',
        'bfpgedeaaibpoidldhjcknekahbikncb/manifest.json': 'e3694e32c0ecc481639a00defc95ce7ba340754aaee3a154afb01159af73b644',
        'cdbbhgbmjhfnhnmgeddbliobbofkgdhe/list.txt': 'c10f6229da13eb102fe73df7b98c2bebbb8fbe17add720763f897d743c4eee27',
        'cdbbhgbmjhfnhnmgeddbliobbofkgdhe/manifest.json': 'b6dbfd0f15d81d2dd4be0550c8747d5bda382716ed0fc6663a02c2e65bcc4bec',
        'dkpggglmbjhgjhachikgmohmecomjndo/list.txt': '09bb05f3f062a1ae5502ac1f9721944ee9bf24b2051ef3af5c36669f9d4f74d5',
        'dkpggglmbjhgjhachikgmohmecomjndo/manifest.json': '4b047810dabf90054af926f691353cab36177cc5fb8b0bc8506ba786db30d49d',
        'gkboaolpopklhgplhaaiboijnklogmbc/EasyList.txt': 'c4ed8fa18960599a69868147ffdc8bc1297b9760de9cfc471b49d38cf09d678e',
        'gkboaolpopklhgplhaaiboijnklogmbc/GPL-3.0.txt': '589ed823e9a84c56feb95ac58e7cf384626b9cbf4fda2a907bc36e103de1bad2',
        'gkboaolpopklhgplhaaiboijnklogmbc/MPL-2.0.txt': '1f256ecad192880510e84ad60474eab7589218784b9a50bc7ceee34c2b91f1d5',
        'gkboaolpopklhgplhaaiboijnklogmbc/NOTICE.txt': '32ffb95a984f48692d8a8b2c8b07c8d23773d630d5d1f50195d1b247427c0b59',
        'gkboaolpopklhgplhaaiboijnklogmbc/list_catalog.json': 'ff5d8c46e39eebb65a8009ed0381c9f01e2261666399c4e7c96c18e510d7f1ea',
        'gkboaolpopklhgplhaaiboijnklogmbc/manifest.json': 'fe05c42bf9468a30d0cf4725726bc826c7367f3920bfdd0197731aa95a273ff0',
        'gkboaolpopklhgplhaaiboijnklogmbc/sources.json': '439f205436c0ccdc2e58f20809a48ab610058d0412ed1c0b2efa1d5d4e0837d6',
        'iodkpdagapdfkphljnddpjlldadblomo/list.txt': '33414c9c357f6e39e1841bea907f2c79d493476c2326954b75b3583a9e740817',
        'iodkpdagapdfkphljnddpjlldadblomo/manifest.json': '4a4d0f76d9978e7059ee621ce3f8f59b4406afa8d31f8e3fca1d3551f9d6a390',
        'jcfckfokjmopfomnoebdkdhbhcgjfnbi/list.txt': '7fc86af46eac080caae9bb286c455703d3fdbba007fdbafe3c45ddc698bac1ef',
        'jcfckfokjmopfomnoebdkdhbhcgjfnbi/manifest.json': 'f53c5635cdc24f4a58d172ca8f1096d3ce4b4521471c13bb61ada09c42fbd4fd',
        'jmfhneobcdckobmonkfjkbknnjjnegoh/list.txt': 'eee1834ea6a0aea9bc56c498dab181f2e77de349a7e99612888ce5f56506f2a7',
        'jmfhneobcdckobmonkfjkbknnjjnegoh/manifest.json': '879acde5061c193b77243ce006e0fbcf54da313c8a04e30a02793352b1b92863',
        'kihnoaefogbkmblfimmibknnmkllbhlf/list.txt': '084bf5221e21b1576cf59c41d486598f3158e3ba10c558cc7cceaabb05f5ee8b',
        'kihnoaefogbkmblfimmibknnmkllbhlf/manifest.json': 'e1e4e98982a6e297650b2e69d01b3e5d73420f4163f6dbd387852213331233be',
        'kngnhekncocklpapdojnmkldddmkfkcb/list.txt': 'd89e4262076603def89de851d2f969c4a0e5fc8942dbf6a5b0aa23510fb2c35b',
        'kngnhekncocklpapdojnmkldddmkfkcb/manifest.json': 'c208b380c544e50ee3ca2009b7d657b54f76acb0e6c5b16ab41d5d4041008f27',
        'mfddibmblmbccpadfndgakiopmmhebop/manifest.json': '0a37381c6e14b606f80321e3e488653ae4200a76dd885c11d1ee3503340a87f0',
        'mfddibmblmbccpadfndgakiopmmhebop/resources.json': '7b575bbdfc500bc88b0956152c4593a0b3400cf5184c3dbbd7bb8b1ed2276251',
        'omagkbhjmgdelnpnlllbjolojcibnifj/list.txt': 'f3cb6200f7bf286328bf8e097d84cce7f0685058135e54a6c5c7a08b6a6be951',
        'omagkbhjmgdelnpnlllbjolojcibnifj/manifest.json': '4209f07142e0fd0289ef5e2b84c664e960e7597491056168447e3f77abe6e7b7',
    }
    for guard_file, expected_sha in guard_files.items():
        relative = os.path.normpath(guard_file)
        source = os.path.join(build_dir, relative)
        target = os.path.join(staging_dir, guard_dir, relative)
        os.makedirs(os.path.dirname(target), exist_ok=True)
        shutil.copyfile(source, target)
        with open(target, 'rb') as packed:
            if hashlib.sha256(packed.read()).hexdigest() != expected_sha:
                raise ValueError('Guard snapshot mismatch: ' + relative)
        g_archive_inputs.append(relative)
    # End Raven Guard packaging staging
    brave_extension_locales_src_dir_path = os.path.realpath(
        os.path.join(
            get_src_dir(),
            'brave',
            'components',
            'brave_extension',
            'extension',
            'brave_extension',
            '_locales',
        )
    )
    CopyExtensionLocalization(
        'raven_player',
        brave_extension_locales_src_dir_path,
        config,
        staging_dir,
        g_archive_inputs,
    )


@override_utils.override_function(globals())
def GetPrevVersion(_, build_dir, _temp_dir, last_chrome_installer, output_name):
    # We override GetPrevVersion because it has an unwanted side effect. The
    # `temp_dir` it gets passed is actually the staging directory. The original
    # GetPrevVersion places the previous version's raven.dll inside this
    # directory. But because it is the staging directory, the DLL then ends up
    # in (chrome.7z in) Brave's installation directory when the delta gets
    # applied. The next delta then sees an unexpected file hash and aborts.
    # The new implementation here returns the previous version without side
    # effects.

    if not last_chrome_installer:
        return ''
    lzma_exec = GetLZMAExec(build_dir)
    prev_archive_file = os.path.join(
        last_chrome_installer, output_name + ARCHIVE_SUFFIX
    )
    chrome_dll_glob = os.path.join(CHROME_DIR, '*', 'raven.dll')
    cmd = [lzma_exec, 'l', '-slt', prev_archive_file, chrome_dll_glob]
    try:
        output = subprocess.check_output(
            cmd, stderr=subprocess.STDOUT, text=True
        )
    except subprocess.CalledProcessError as e:
        # pylint: disable=raise-missing-from
        raise Exception(
            "Error while running cmd: %s\n"
            "Exit code: %s\n"
            "Command output:\n%s" % (e.cmd, e.returncode, e.output)
        )
    prefix, suffix = chrome_dll_glob.split('*')
    pattern = re.escape(prefix) + r'(\d+\.\d+\.\d+\.\d+)' + re.escape(suffix)
    match = re.search(pattern, output)
    assert match, "Could not find " + pattern + " in output:\n" + output
    return match.group(1)


@override_utils.override_function(globals())
def CreateArchiveFiles(
    original_function, options, staging_dir, current_version, prev_version
):
    # At least as of this writing, `current_version` and `prev_version` are
    # actually two-tuple build numbers y.z, not four-tuple version numbers
    # w.x.y.z.
    current_version_full = BuildVersion()
    SignAndCopyPreSignedBinaries(
        options.skip_signing,
        options.output_dir,
        staging_dir,
        current_version_full,
    )
    return original_function(
        options, staging_dir, current_version, prev_version
    )


@override_utils.override_function(globals())
def PrepareSetupExec(original_function, options, current_version, prev_version):
    if options.skip_signing:
        return original_function(options, current_version, prev_version)
    build_dir_before = options.build_dir
    options.build_dir = join(options.build_dir, 'presigned_binaries')
    try:
        return original_function(options, current_version, prev_version)
    finally:
        options.build_dir = build_dir_before


def CopyExtensionLocalization(
    extension_name, locales_src_dir_path, config, staging_dir, g_archive_inputs
):
    """Copies extension localization files from locales_src_dir_path to
    \\<out_gen_dir>\\chrome\\installer\\mini_installer\\mini_installer
    \\temp_installer_archive\\Chrome-bin\\<version>\\resources\\extension_name
    \\_locales
    """
    locales_dest_path = staging_dir
    locales_dest_path = os.path.join(
        locales_dest_path,
        config.get('GENERAL', 'raven_resources.pak'),
        'resources',
        extension_name,
        '_locales',
    )
    locales_dest_path = os.path.realpath(locales_dest_path)
    shutil.rmtree(locales_dest_path, ignore_errors=True)
    shutil.copytree(locales_src_dir_path, locales_dest_path)
    # The "nb" locale is a subset of "no". Chromium uses the former, while
    # Transifex uses the latter. To integrate with Transifex, our code renames
    # "nb" to "no". But we still need to present "nb" to Chromium. The following
    # code achieves this:
    os.rename(
        os.path.join(locales_dest_path, 'no'),
        os.path.join(locales_dest_path, 'nb'),
    )
    # Files are copied, but we need to inform g_archive_inputs about that
    for root, _, files in os.walk(locales_dest_path):
        for name in files:
            rel_dir = os.path.relpath(root, locales_dest_path)
            rel_file = os.path.join(rel_dir, name)
            candidate = os.path.join(
                '.', 'resources', extension_name, '_locales', rel_file
            )
            g_archive_inputs.append(candidate)


def SignAndCopyPreSignedBinaries(
    skip_signing, output_dir, staging_dir, current_version
):
    if not skip_signing:
        sign_binaries(staging_dir)
        # Copy pre-signed files into the staging directory. This is important
        # when Widevine host verification is enabled, because it ensures that
        # the associated .sig files remain valid.
        src_dir = os.path.join(output_dir, 'presigned_binaries')
        chrome_dir = os.path.join(staging_dir, CHROME_DIR)
        version_dir = os.path.join(chrome_dir, current_version)
        shutil.copy(os.path.join(src_dir, 'raven.exe'), chrome_dir)
        shutil.copy(os.path.join(src_dir, 'raven.dll'), version_dir)

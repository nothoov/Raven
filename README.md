# Raven 1.101.64 for Windows x64

This archive supplies the modified Mozilla Public License 2.0 source files
for the Windows build identified below. The license is in LICENSE and at
https://www.mozilla.org/MPL/2.0/. Each file retains its existing notices.

* Raven-1.101.64-Setup-x64.exe SHA-256 b9635fb4e1907377fa0ca1a36fbcc8f3224a3c0bc6da2c0b22df55bdbb6403f3
* Raven-1.101.64-Windows-x64.zip SHA-256 30bb8b7c1fda7bc6dc9c1ac0c9b7cc073e80c3b12bdc7f506272cc622937b33c

## Browser

Obtain the unchanged core files from the pinned upstream revision at
https://github.com/brave/brave-core/tree/c144fb58e523f3bc40fc4c79ab9b306fc0416063
and overlay the contents of brave-core/ at the root of that checkout.
File paths follow the upstream source tree. The setup header under chromium/
uses its location in the Chromium source tree.

## Translation

The translation sources are in translate/engine/. See NOTICE.txt there for
the upstream Bergamot project, version 0.4.9 package, and model information.
The JavaScript loader and WebAssembly runtime are unchanged. Language models
are downloaded on demand.

## Filter data

The readable filter data is supplied directly inside the 159.1.101.64/
directory of the Windows package and installed application. The folder
gkboaolpopklhgplhaaiboijnklogmbc/ contains list_catalog.json, sources.json
with pinned inputs and checksums, NOTICE.txt and the related licenses.
The packaged resources are in mfddibmblmbccpadfndgakiopmmhebop/resources.json.
The lists are in list.txt under their component IDs in the catalog.
The notices there identify the licenses of individual inputs.

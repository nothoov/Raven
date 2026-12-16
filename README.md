# Raven 1.101.63 for Windows x64

This archive supplies the modified Mozilla Public License 2.0 source files
for the Windows build identified below. The license is in LICENSE and at
https://www.mozilla.org/MPL/2.0/. Each file retains its existing notices.

* Raven-1.101.63-Setup-x64.exe SHA-256 b8e4bcb7024d10dc2d3609726e537daa57dd6085787a299f258d39febfaecf00
* Raven-1.101.63-Windows-x64.zip SHA-256 c391ad182fb78ef60dd6a799f776e8b715c13876752f10d0f4bcb7b58489dede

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

The readable filter data is supplied directly inside the 159.1.101.63/
directory of the Windows package and installed application. The folder
gkboaolpopklhgplhaaiboijnklogmbc/ contains list_catalog.json, sources.json
with pinned inputs and checksums, NOTICE.txt and the related licenses.
The packaged resources are in mfddibmblmbccpadfndgakiopmmhebop/resources.json.
The lists are in list.txt under their component IDs in the catalog.
The notices there identify the licenses of individual inputs.

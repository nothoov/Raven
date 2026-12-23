# Raven 1.101.67 for Windows x64

This archive supplies the modified Mozilla Public License 2.0 source files
for the Windows build identified below. The license is in LICENSE and at
https://www.mozilla.org/MPL/2.0/. Each file retains its existing notices.

* Raven-1.101.67-Setup-x64.exe SHA-256 ee77e16799c7ab623b349bb1a9c869a90ec1d4b7e0e7a58add4631c3c424debb
* Raven-1.101.67-Windows-x64.zip SHA-256 fd0dd9a9d92c0c1d79a7bcc5286c04915b6f2413292ee72f5fca396eada3e505

## Browser

Obtain the unchanged core files from the pinned upstream revision at
https://github.com/brave/brave-core/tree/7f787fb072e48b9d49afea29a657e411b96e5d10
and overlay the contents of brave-core/ at the root of that checkout.
File paths follow the upstream source tree. The setup header under chromium/
uses its location in the Chromium source tree.

## Translation

The translation sources are in translate/engine/. See NOTICE.txt there for
the upstream Bergamot project, version 0.4.9 package, and model information.
The JavaScript loader and WebAssembly runtime are unchanged. Language models
are downloaded on demand.

## Filter data

The readable filter data is supplied directly inside the 159.1.101.67/
directory of the Windows package and installed application. The folder
gkboaolpopklhgplhaaiboijnklogmbc/ contains list_catalog.json, sources.json
with pinned inputs and checksums, NOTICE.txt and the related licenses.
The packaged resources are in mfddibmblmbccpadfndgakiopmmhebop/resources.json.
The lists are in list.txt under their component IDs in the catalog.
The notices there identify the licenses of individual inputs.

# Raven 1.101.66 for Windows x64

This archive supplies the modified Mozilla Public License 2.0 source files
for the Windows build identified below. The license is in LICENSE and at
https://www.mozilla.org/MPL/2.0/. Each file retains its existing notices.

* Raven-1.101.66-Setup-x64.exe SHA-256 6acdabcd093f92e5f8445eda76fc21150262ea99ad3fe6e8091b5cef52ea913a
* Raven-1.101.66-Windows-x64.zip SHA-256 21f4f668b07bb0c55a71fa44e86142babb2be5df2fd49e02fef5fcbfb26670f2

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

The readable filter data is supplied directly inside the 159.1.101.66/
directory of the Windows package and installed application. The folder
gkboaolpopklhgplhaaiboijnklogmbc/ contains list_catalog.json, sources.json
with pinned inputs and checksums, NOTICE.txt and the related licenses.
The packaged resources are in mfddibmblmbccpadfndgakiopmmhebop/resources.json.
The lists are in list.txt under their component IDs in the catalog.
The notices there identify the licenses of individual inputs.

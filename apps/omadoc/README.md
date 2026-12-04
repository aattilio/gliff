# Omadoc

![Omadoc showing a sample PDF](share/omadoc-preview.png)

Omadoc is Omarchy's C++ and Qt Quick PDF reader. It opens PDFs, searches their text, and lets you fill AcroForm text, choice, and button fields. It saves filled forms as a new PDF so the source file stays unchanged. Digital signatures remain the job of Signed.

Omadoc uses Poppler's Qt 6 interface. XFA forms are not supported by Poppler; Omadoc leaves those documents readable but does not offer form editing for them.

Build it from the monorepo root with `cmake -S . -B build/omadoc -DOMARCHY_APP=omadoc`, then `cmake --build build/omadoc`. It follows the active Omarchy theme and language.

The Poppler Qt 6 interface is licensed under GPL-2.0-or-later. The theme and translation files copied from other Omarchy apps retain their MIT attribution in the source files.

# Local build prerequisites

Before configuring, supply authorized copies of the files listed in
`cmake/local-dependencies.json` at their exact repository-relative paths. The
manifest records SHA-256 hashes of the versions used for the successful Release
build. These files are ignored by Git and are not distributed in this repository.

The local migration obtained these prerequisites from the existing Portal 2 engine
workspace: the modern-toolset puzzle-editor archive, ATI texture-compression archive,
and protobuf 2.3.0 compiler. The puzzle editor and ATI implementation sources are not
included. A different archive/compiler version is unvalidated; matching filenames
alone do not establish ABI compatibility. CMake fails early if any file is absent.

The existing retail import libraries remain in the SDK. To regenerate tier0/vstdlib
imports from your own installed Portal 2 DLLs, install Python pefile and run
`python tools/make_import_libs.py --game "D:/SteamLibrary/steamapps/common/Portal 2"`.
The script discovers the installed Visual Studio library tool. This operation does
not change the game installation.

# Cpp_MusicManager_Personal Architecture

## 1. Executive summary

Cpp_MusicManager_Personal is a small Windows-oriented C++ console application for loading a song catalog from a comma-separated text file and maintaining an in-memory personal playlist. The application is an educational/prototype codebase with a direct console UI and header-only collection/domain types.

The current repository contains two build paths:

- A Visual Studio/MSBuild solution that targets Windows platforms and uses `v143`.
- A CMake 3.20+ project that generates Visual Studio projects and builds a C++17 executable named `MusicLibraryManager`.

There is no database, Qt UI, test suite, or persisted playlist in the current implementation. Songs exist only while the process is running, and the selected input file is read at startup.

The implementation is currently verified to build successfully through CMake in Debug configuration.

## 2. Repository scope and inventory

### Source files

| Path | Role |
| --- | --- |
| [Cpp_MusicManager_Personal.cpp](Cpp_MusicManager_Personal/Cpp_MusicManager_Personal.cpp) | Application entry point, console menu, startup file loading, and primary application operations. |
| [Song.h](Cpp_MusicManager_Personal/Song.h) | `Song` domain model containing ID, track title, and artist. |
| [Node.h](Cpp_MusicManager_Personal/Node.h) | Doubly linked-list node template containing generic data and previous/next pointers. |
| [List.h](Cpp_MusicManager_Personal/List.h) | Generic doubly linked `List<T>` used to represent the personal playlist. |

### Build and workspace files

| Path | Role |
| --- | --- |
| [Cpp_MusicManager_Personal.sln](Cpp_MusicManager_Personal.sln) | Visual Studio solution entry point. |
| [Cpp_MusicManager_Personal.vcxproj](Cpp_MusicManager_Personal/Cpp_MusicManager_Personal.vcxproj) | Visual Studio executable project, source/header inventory, toolset, and platform settings. |
| [Cpp_MusicManager_Personal.vcxproj.filters](Cpp_MusicManager_Personal/Cpp_MusicManager_Personal.vcxproj.filters) | Visual Studio Solution Explorer grouping metadata. |
| [CMakeLists.txt](Cpp_MusicManager_Personal/CMakeLists.txt) | CMake executable definition and C++17 configuration. |
| [tasks.json](.vscode/tasks.json) | VS Code `cl.exe` build task for the active source file. |
| [settings.json](.vscode/settings.json) | Local VS Code CMake source-directory setting. |
| [.gitignore](.gitignore) | Standard Visual Studio/build-result ignore rules. |
| [README.md](README.md) | Minimal project title only. |

### Generated and local artifacts

The repository contains generated build directories and binaries, including `build/`, Visual Studio intermediate directories, `.pdb`, `.obj`, `.exe`, `.ilk`, and `.vs/` metadata. The tracked executable is [Cpp_MusicManager_Personal.exe](Cpp_MusicManager_Personal/Cpp_MusicManager_Personal.exe). These artifacts are build output or local IDE state, not source architecture. The CMake build directory is currently configured for Visual Studio and contains Debug, Release, MinSizeRel, and RelWithDebInfo configurations.

No tracked song `.txt`, `.csv`, `.db`, or `.sqlite` data file is present.

## 3. Application type

This is a single-process, Windows console application. It has no network layer, graphical framework, service boundary, or persistent storage in its current form.

The process lifecycle is:

1. Prompt for a filename.
2. Build `C:/temp/<filename>`.
3. Parse the file into an in-memory `std::vector<Song>`.
4. Create a `map<string, size_t>` mapping textual IDs to vector indexes.
5. Present a menu backed by direct `std::cin`/`std::cout` calls.
6. Manage a separate doubly linked playlist in memory.
7. Exit when the user enters `-1`.

## 4. Current runtime architecture

```text
Standard input/output
        |
        v
mainHub() console menu
        |
        +--> editPersonalSongs()
        |       +--> global vector<Song> catalog
        |       +--> ID map
        |       +--> List<Song> personal playlist
        |
        +--> searchPersonal() --> doubly linked List<Song>
        +--> searchGlobal() --> placeholder only
        +--> displayPersonalSongs() --> List<Song>
        +--> displaySongDatabase() --> std::vector<Song>
        |
C:/temp/<filename> --> comma parser --> std::vector<Song>
```

The application currently combines presentation, orchestration, parsing, and in-memory operations in `Cpp_MusicManager_Personal.cpp`; it has no separate UI, service, repository, or persistence layers.

## 5. Major components

### `Song`

`Song` in [Song.h](Cpp_MusicManager_Personal/Song.h) is a mutable value object with:

- `int id`
- `std::string track`
- `std::string artist`

It provides setters, getters, stream output, and equality based on ID. `titleCase()` is present but is not called by the startup import path or menu operations.

### `List<T>` and `Node<T>`

`Node<T>` stores data and bidirectional pointers. `List<T>` in [List.h](Cpp_MusicManager_Personal/List.h) provides:

- Front/back insertion
- Front/back removal
- Linear find
- Erase by value
- Erase by ID
- ID lookup
- Stream traversal/output

The playlist is `List<Song> myPlaylist`; catalog songs are copied from `vector<Song>` into playlist nodes.

### Catalog index

`typedef map<string, size_t> DBmap` maps the input ID string to a position in the catalog vector. This supports ID lookup when adding to the playlist.

### Console operations

The menu in [Cpp_MusicManager_Personal.cpp](Cpp_MusicManager_Personal/Cpp_MusicManager_Personal.cpp) exposes:

1. Add or remove a catalog song from the personal playlist.
2. Search the personal playlist by ID.
3. Search the global/input catalog; currently implemented as a placeholder.
4. Display the personal playlist.
5. Display the complete catalog.
6. Exit with `-1`.

## 6. Data flow

The startup parser in [Cpp_MusicManager_Personal.cpp](Cpp_MusicManager_Personal/Cpp_MusicManager_Personal.cpp) reads one record using comma separators:

```text
ID,Track title,Artist
```

For each record it:

1. Uses `getline()` for ID and track.
2. Uses `getline()` through the end of the line for artist.
3. Converts ID with `stoi()`.
4. Pushes a `Song` into `db`.
5. Stores `db.size() - 1` in `idMap`.

The expected file therefore cannot live outside `C:/temp/`, and the filename is entered without a directory.

## 7. Current build

### Visual Studio/MSBuild

[Cpp_MusicManager_Personal.sln](Cpp_MusicManager_Personal.sln) opens a Visual Studio 17 solution. The project in [Cpp_MusicManager_Personal.vcxproj](Cpp_MusicManager_Personal/Cpp_MusicManager_Personal.vcxproj):

- Uses configuration type `Application`
- Uses the `v143` platform toolset
- Targets Windows SDK `10.0`
- Defines Debug/Release configurations for Win32, x64, and ARM64
- Uses a Console subsystem
- Compiles [Cpp_MusicManager_Personal.cpp](Cpp_MusicManager_Personal/Cpp_MusicManager_Personal.cpp) and includes all three current headers

The solution has no test project or separate library targets.

### CMake

[CMakeLists.txt](Cpp_MusicManager_Personal/CMakeLists.txt) defines:

- CMake minimum: `3.20`
- Project: `MusicLibraryManager`
- Version: `1.0`
- Language: C++
- C++ standard: C++17 required
- One executable target: `MusicLibraryManager`
- Private source include directory

The repository's current CMake cache shows CMake 4.5.1, the Visual Studio 2022/18 Build Tools compiler, host/target x64 toolchain, and a Visual Studio generator. The CMake build was validated successfully:

```text
cmake --build build --config Debug
MusicLibraryManager.vcxproj -> build\Debug\MusicLibraryManager.exe
```

The CMake target currently compiles the `.cpp` directly; the headers are included through source references rather than listed in the target.

## 8. Current feature status

| Feature | Status |
| --- | --- |
| Load catalog by filename | Implemented; fixed to `C:/temp/<filename>` |
| Parse ID, track, and artist | Implemented; no validation or quoted-CSV support |
| Display catalog | Implemented |
| Add catalog song to personal playlist | Implemented |
| Remove song from personal playlist by ID | Implemented |
| Search personal playlist by ID | Implemented, but currently mutates/removes state through `entryExist()` |
| Search input catalog | UI option exists, implementation is placeholder |
| Persist catalog or playlist | Not implemented |
| Graphical interface | Not implemented |
| Database | Not implemented |
| Unit/integration tests | Not present |
| Song editing/deletion in catalog | Utility functions exist, but are not connected to the menu |
| Title-case artist formatting | Implemented in `Song`, but not integrated |

## 9. Known implementation risks

These items should be resolved before or during migration:

1. `searchPersonal()` is a menu loop that never uses the selected `answer` value correctly. `answer` remains `2`, so `do`/`while (answer != -1)` cannot terminate from normal input.
2. `entryExist()` searches and prints a found song but then rewires the list around `current` and deletes no node; because it updates head/tail in some branches, lookup can corrupt or alter the playlist.
3. `List<T>::~List()` is empty, so nodes in a normally destroyed list are not released.
4. `pop_front()` is not implemented.
5. `pop_back()` decrements `size` twice for a one-node list and does not decrement for the normal branch, which is inconsistent.
6. `searchGlobal()` is only a `Test` print.
7. Catalog and playlist state are disconnected: playlist nodes copy `Song` values rather than referencing catalog entities.
8. Startup parsing assumes exactly three comma-separated fields, allows no whitespace/format validation, and has no protection around `stoi()`.
9. The fixed `C:/temp/` input path is neither configurable nor cross-platform.
10. `main()` is valid C++ but the project does not consistently use safer modern patterns.
11. `findSong()` and `deleteSong()` operate on `std::vector<Song>` but are not exposed through the current menu.
12. Address values are printed in the linked-list output; this is unsuitable for stable/persistent data and exposed UI state.
13. No automated tests cover parsing, list operations, or menu behavior.

## 10. Proposed target architecture: CMake, Qt, SQLite

### Proposed layering

```text
Qt Widgets or Qt Quick UI
            |
            v
Application/use-case services
            |
     +------+------+ 
     |             |
     v             v
Domain models   Repository interfaces
                    |
                    v
             SQLite implementation
                    |
                    v
               music.db
```

The target should have the Qt UI depend on application services, services depend on repository interfaces, and the SQLite repository implement those interfaces. Domain code should not depend on Qt or SQL types.

### Proposed modules

```text
src/
  app/
    main.cpp
  core/
    Song.h/.cpp
    Playlist.h/.cpp
  application/
    MusicLibraryService.h/.cpp
  data/
    Database.h/.cpp
    SQLiteSongRepository.h/.cpp
  ui/
    MainWindow.h/.cpp
    MainWindow.ui
    models/
      SongTableModel.h/.cpp
      PlaylistModel.h/.cpp
tests/
resources/
migrations/
CMakeLists.txt
```

The exact split can evolve, but source should not remain monolithic as it is today.

### Proposed domain model

Use a stable domain identity separate from UI text:

```cpp
struct Song {
    int64_t id;
    std::string title;
    std::string artist;
};

struct PlaylistItem {
    int64_t id;
    int64_t songId;
    int position;
};
```

Map Qt or SQL row data at the repository boundary. Preserve the existing default behavior only until migration tests establish compatibility.

### Proposed SQLite schema

```sql
CREATE TABLE songs (
    id INTEGER PRIMARY KEY,
    title TEXT NOT NULL,
    artist TEXT NOT NULL
);

CREATE TABLE playlists (
    id INTEGER PRIMARY KEY,
    name TEXT NOT NULL UNIQUE
);

CREATE TABLE playlist_items (
    playlist_id INTEGER NOT NULL,
    position INTEGER NOT NOT NULL,
    song_id INTEGER NOT NULL,
    PRIMARY KEY (playlist_id, position),
    FOREIGN KEY (playlist_id) REFERENCES playlists(id) ON DELETE CASCADE,
    FOREIGN KEY (song_id) REFERENCES songs(id) ON DELETE RESTRICT,
    UNIQUE (playlist_id, song_id)
);
```

`UNIQUE (playlist_id, song_id)` can be removed if duplicate songs are a required playlist feature. Position updates should use a transaction.

## 11. CMake and Qt design

Use the repository root as the CMake source directory and keep `build/` generated and ignored.

Recommended targets:

- `musicmanager_core`: domain types and pure in-memory logic
- `musicmanager_app`: use cases and repository interfaces
- `musicmanager_data`: SQLite implementation
- `musicmanager_ui`: Qt widgets and Qt models
- `MusicLibraryManager`: executable target
- `musicmanager_tests`: unit tests

A Qt configuration may use Qt 6 Widgets:

```cmake
find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

target_link_libraries(MusicLibraryManager PRIVATE
    Qt6::Widgets
    Qt6::Sql
)
```

Qt SQL provides SQLite integration and Qt connection lifetime, while preserving an application-facing repository abstraction. If low-level SQL behavior is preferred, use SQLite through a small repository implementation and CMake's package manager or vendoring policy.

Qt `QFileDialog` should replace the fixed `C:/temp/` path. The application should choose a cross-platform writable database location, such as `QStandardPaths::AppDataLocation`, and expose the selected location or create it automatically.

## 12. High-level migration plan

### Phase 0: Baseline and constraints

- Remove generated build output and IDE metadata from source-control scope if they are not intentional deliverables.
- Add a representative catalog fixture.
- Document the existing menu and file format.
- Add test tooling and CI.
- Record intended behavior for add, remove, search, and display.

Exit criteria: a clean checkout can configure and build, and baseline behavior is executable or explicitly documented.

### Phase 1: Isolate domain behavior

- Move `Song` into a non-Qt C++ module.
- Replace `List<T>` with a tested standard data structure or a tested domain playlist implementation.
- Extract parsing, catalog lookup, and playlist use cases from `main()`.
- Fix the linked-list lifecycle and lookup/removal defects.
- Remove address printing from application data output.

Exit criteria: parser and catalog/playlist operations have passing unit tests and no Qt or database dependency.

### Phase 2: Add SQLite persistence

- Add migration/connection setup.
- Create `SongRepository`, `PlaylistRepository`, and SQLite implementations.
- Import text catalogs through a validated parser.
- Transactionally persist playlist order and deletions.
- Add database error reporting.

Exit criteria: catalog and playlist survive process restarts and malformed inputs do not corrupt the database.

### Phase 3: Introduce Qt

- Add a Qt executable target through CMake.
- Create a main window with catalog table, playlist table, search control, import action, add action, and remove action.
- Add Qt models around repository-returned domain objects.
- Move menu operations to application service calls.

Exit criteria: all current usable features work through Qt and the console entry point is no longer required.

### Phase 4: Compatibility and quality

- Preserve/import existing comma-separated catalogs.
- Add search across title and artist.
- Add reordering if desired.
- Add settings for database/location behavior.
- Run Debug and Release builds for supported platforms.
- Add packaging/deployment configuration, especially Qt runtime deployment on Windows.

Exit criteria: documented migration from catalog text to SQLite is successful and the app ships with an installer or deployable package strategy.

## 13. Migration acceptance criteria

The migration should be considered complete when:

- CMake from the repository root configures and builds on a supported compiler.
- Qt is discovered through CMake rather than a hard-coded IDE path.
- SQLite is initialized automatically with schema migrations.
- Existing three-column catalog data imports without fixed `C:/temp/` assumptions.
- Catalog and playlist changes persist across restarts.
- Search is non-destructive and reports success/not found accurately.
- Add/remove operations preserve playlist order.
- Invalid IDs and malformed rows produce actionable UI errors.
- Unit tests cover domain and repository behavior.
- No raw memory-managed playlist nodes remain in application code.
- Generated build directories and binaries are excluded from source control.

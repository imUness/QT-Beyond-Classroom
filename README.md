# Beyond the Classroom

A desktop app for BMCC students to find clubs, RSVP to events, and read club
announcements. Written in C++ with Qt 6 for the interface.

## Features

- **Clubs**: search by name or topic, filter by category, see details, join or leave.
- **Events**: list of upcoming events, RSVP or cancel, full events are blocked.
- **Announcements**: news from clubs, newest first. You can post for clubs you joined.

## Project structure

```
CMakeLists.txt
src/
    main.cpp          starts the app and sets the colors
    Data.h / .cpp     Club, Event, Announcement and the DataStore class (plain C++, no Qt)
    MainWindow.h/.cpp window with the sidebar
    Pages.h / .cpp    the Clubs, Events and Announcements pages
data/
    clubs.txt
    events.txt
    announcements.txt
```

All data is stored in the text files in `data/`. Each line is one record and the
fields are separated by `|`. When you join a club, RSVP, or post, the program
rewrites the file, so your changes are still there next time you open it.

## Building

You need CMake, a C++17 compiler and Qt 6.

- Windows: install Qt from qt.io (choose the MSVC 64-bit version) and Visual Studio Build Tools.
- macOS: `brew install qt cmake`
- Linux: `sudo apt install qt6-base-dev cmake g++`

macOS / Linux:
```bash
cmake -B build
cmake --build build
./build/BeyondTheClassroom
```

Windows (PowerShell, change the Qt path to your version):
```powershell
cmake -B build -DCMAKE_PREFIX_PATH="C:\Qt\6.8.0\msvc2022_64"
cmake --build build --config Release
C:\Qt\6.8.0\msvc2022_64\bin\windeployqt.exe build\Release\BeyondTheClassroom.exe
.\build\Release\BeyondTheClassroom.exe
```

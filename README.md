# Beyond the Classroom

A desktop app for BMCC students to find clubs, RSVP to events, and read club
announcements. Written in C++ with Qt 6.

## Features

- **Accounts**: sign up and log in. Passwords are stored as SHA-256 hashes, never as plain text.
  Each student has their own joined clubs and RSVPs.
- **Clubs**: filter by name or category, see details, join or leave.
- **Events**: upcoming events, RSVP or cancel. Full events can't be joined.
- **Announcements**: news from clubs, newest first. You can post for clubs you joined.
- **Search**: one search box for clubs, events and announcements. Double-click a result to open its club.
- **Account page**: edit your name and major, change your password, see your clubs and events, log out.

Demo account: username `student`, password `bmcc2026`

## Project structure

```
CMakeLists.txt
src/
    main.cpp            starts the app, colors (stylesheet), login -> main window loop
    Data.h / .cpp       Club, Event, Announcement, User and the DataStore class (JSON load/save)
    MainWindow.h/.cpp   window with the sidebar
    Pages.h / .cpp      Clubs, Events and Announcements pages
    SearchPage.h/.cpp   Search page
    Account.h / .cpp    login window and Account page
data/
    clubs.json
    events.json
    announcements.json
    users.json
```

All data is saved in the JSON files in `data/`, using Qt's built-in JSON classes
(`QJsonDocument`, `QJsonArray`, `QJsonObject`). Every change (joining a club, RSVP,
posting, editing your profile) is written to disk right away.

## Building

You need CMake, a C++17 compiler and Qt 6.

macOS / Linux:
```bash
cmake -B build -DCMAKE_PREFIX_PATH=<path to Qt, e.g. ~/Qt/6.5.3/macos>
cmake --build build
./build/BeyondTheClassroom
```

Windows (PowerShell):
```powershell
cmake -B build -DCMAKE_PREFIX_PATH="C:\Qt\6.8.3\msvc2022_64"
cmake --build build --config Release
C:\Qt\6.8.3\msvc2022_64\bin\windeployqt.exe build\Release\BeyondTheClassroom.exe
.\build\Release\BeyondTheClassroom.exe
```

The app reads and writes the `data/` folder of this project. To reset the data after
testing, run `git checkout data/`.

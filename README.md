# HealthTracker

A local-first health-tracking desktop app with a C++/Qt 6 interface and Python API. The UI uses a modern design system (gradient brand icon, segmented icon navigation, elevated cards, and a branded two-panel login screen) across tracking, charts, calendar, reports, profile, and settings views. App and UI icons live in `assets/icons/`; regenerate the Windows `.ico` with `python assets/make_icons.py`.

## Features

- Daily dashboard for steps, calories, water, sleep, heart rate, tasks, and health score.
- Responsive card grid: one column below 560 px, two columns from 560–1039 px, and three columns at 1040 px and wider. Mobile keeps compact navigation and touch-friendly actions; light and dark themes share the blue/cyan accent palette.
- Track weight, exercise, sleep times, meals, mood, medication, journal entries, and appointments.
- Set step, water, sleep, and calorie goals; log water and steps toward circular progress rings.
- First-run profile setup ("log in" with your name): the app asks for name, age, height, weight, a profile line and avatar colour, and hobbies (comma-separated), with optional emergency details. Reopen it any time from the header avatar button or Profile → Edit profile. Completing it enables the "Recommended for you" card on Today: rule-based, age- and hobby-tailored guidance for steps (age-banded daily range vs. your week average), workouts (weekly minutes vs. guideline, activities matched to your hobbies, low-impact options for older adults), heart rate (resting range and age-estimated max), blood pressure (latest category), and sleep (age-band range) — general wellness guidance, not medical advice. The optional Takoyo AI recommendations remain available separately.
- Steps chart with Daily/Weekly views in the reference style (y-axis gridlines, orange goal line with a "Goal" flag, sky-blue bars, dark-blue current bar): Weekly shows one bar per day for the last seven days (labelled Yesterday/Today where applicable); Daily shows today's steps in eight 3-hour blocks against a prorated per-block goal (daily goal ÷ 8). Log steps per hour ("Log hourly steps", hour 0–23) to fill the daily breakdown; hourly totals always reconcile with the daily total, and setting a new daily total rescales the hourly breakdown proportionally. Hover any bar for its exact step count.
- BMI calculation with underweight, normal, overweight, and obese visual bands. BMI is informational and is not a diagnosis.
- Weight trend, weekly exercise, meal-calorie distribution, and 7-day blood pressure (systolic/diastolic in the Heart Rate card) charts.
- Activity calendar with appointment edit/delete, daily/weekly/monthly and custom-range reports, healthy-day streaks, and four goal badges.
- PDF reports with daily activity charts and comparisons to the previous period.
- Configurable in-app water, workout, sleep, and medication reminders, plus a notification center and medication reminder popups while the app is running.
- Automatic previous-version snapshot beside the local data file, and explicit backup export/restore.
- Searchable health history, older-record archive filters, and complete CSV export of supported history records.
- Confirmed local data reset that clears profile/records and removes the automatic previous-version snapshot.
- Optional Takoyo Engine recommendations through its authenticated loopback Local API. The user must explicitly opt in for each request.
- Local username/password login screen (first run creates the account; the header has Log out, and Edit profile can change the username and password). Passwords are hashed with PBKDF2-HMAC-SHA256 and never stored in plaintext or included in backups.

## Local data and privacy

The app does not require an account or cloud service. The Python service persists its JSON data at `%APPDATA%\HealthTracker\health_data.json` on Windows, or in the platform's user data directory elsewhere (`$XDG_DATA_HOME/HealthTracker` or `~/.local/share/HealthTracker` on Linux, `~/Library/Application Support/HealthTracker` on macOS). `HEALTH_TRACKER_DATA_PATH` can override this location. A `.bak` snapshot of the previous saved version is maintained beside the data file. This file and exported backups are **not encrypted**; protect the operating-system account and device. Avoid entering information you do not want stored locally.

The login screen is a local, single-user gate for this desktop app, not an account service: there is no password recovery, so forgetting the password means clearing local data (Profile → delete health data) and creating a new login. Only a salted PBKDF2-HMAC-SHA256 hash of the password is stored, in the same JSON file; backups exclude the hash/salt, and restoring a backup asks you to create a fresh login. The loopback API's other endpoints are not token-guarded beyond being reachable only from this machine. Emergency details are stored in the same local JSON file. Reminders are checked in-app while HealthTracker is running; they are not operating-system notifications. Smartwatch sync, social challenges, and external health-data imports are not connected.

The Profile page can search records, browse records before a selected date, export history to CSV, and permanently clear the current local profile and its automatic `.bak` snapshot after confirmation. This is a logical deletion, not a forensic secure erase; separately exported backups or operating-system/device backups are unaffected. Health information remains unencrypted. Step history is retained for the current seven-day chart plus per-hour step records used by the daily steps chart, and water intake is stored as a daily total rather than individual dated events.

### Optional Takoyo setup

Install/start Takoyo and enable its Local API. The client defaults to `http://127.0.0.1:8765`, checks `GET /health`, and sends `POST /chat` using the `local` provider and a bearer token. It refuses non-loopback URLs, never logs the token, and does not send profile, emergency, journal, or medication details. For each request, the user confirms that today's steps, water, sleep, exercise minutes, and meal count may be sent to Takoyo on this device. Recommendations are general wellness ideas, not medical advice.

Set the URL and token in the environment before launching HealthTracker:

```powershell
$env:HEALTHTRACKER_TAKOYO_URL = "http://127.0.0.1:8765"
$env:HEALTHTRACKER_TAKOYO_TOKEN = "<token from Takoyo Settings>"
.\HealthTracker.exe
```

```bash
export HEALTHTRACKER_TAKOYO_URL="http://127.0.0.1:8765"
export HEALTHTRACKER_TAKOYO_TOKEN="<token from Takoyo Settings>"
./HealthTracker
```

The Python client can also read a recognizable Local API token field from `~/.takoyo/config.json`. `TAKOYO_CONFIG_PATH` can select an alternate config file. Missing or invalid credentials and an unavailable Takoyo service are reported in the app rather than silently replaced with mock AI output.

## Cross-platform build and run

### Requirements

- **Python 3.10+** (for the backend API)
- **CMake 3.16+**
- **C++17 compiler** (GCC 10+, Clang 12+, MSVC 2019+)
- **Qt 6.2+** with Widgets, Network, and Svg modules

### Windows (PowerShell)

```powershell
# Build using the provided script
.\build.ps1 -BuildType Release -QtPath "C:\Qt\6.8.3\mingw_64"

# Or manually with CMake
cmake -S . -B build -G Ninja `
  -DCMAKE_CXX_COMPILER=C:\Qt\Tools\mingw1310_64\bin\g++.exe `
  -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\mingw_64
cmake --build build --config Release

# Run
.\build\HealthTracker.exe
```

**Deploy Qt libraries for distribution:**
```powershell
# From Qt Developer Command Prompt
windeployqt --release --no-translations build\HealthTracker.exe
```

**Create portable package:**
```powershell
.\package_windows.ps1 -BuildDir build -QtPath "C:\Qt\6.8.3\mingw_64"
```

**Create installer (requires Inno Setup):**
```powershell
.\package_windows.ps1 -BuildDir build -QtPath "C:\Qt\6.8.3\mingw_64" -CreateInstaller
iscc HealthTracker.iss
```

### Linux (bash)

```bash
# Build using the provided script
./build.sh Release

# Or manually with CMake
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel

# Run
./build/HealthTracker
```

**Create AppImage for distribution:**
```bash
# Install linuxdeployqt and appimagetool first
./create_appimage.sh build
# Output: HealthTracker-linux.AppImage
```

### macOS (bash/zsh)

```bash
# Build using the provided script
./build.sh Release

# Or manually with CMake
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel

# Run
./build/HealthTracker
```

**Create .app bundle for distribution:**
```bash
# Requires Qt macOS installation
./create_macos_bundle.sh build /opt/Qt/6.8.3/macos
# Output: HealthTracker.app and HealthTracker-macos.dmg
```

### Single-executable build (Python API embedded)

The Python backend is built with PyInstaller and staged at
`embedded/HealthTrackerAPI.exe` (no extension on Linux/macOS). CMake then
embeds that file into the Qt application as a resource, so the finished
build is one `HealthTracker.exe` — no separate `HealthTrackerAPI*.exe`
needs to be shipped or copied next to the UI. At startup the UI extracts
the embedded API to a temporary folder, launches it on a random loopback
port, and removes it when the window closes. (Qt runtime DLLs are still
deployed beside the executable with `windeployqt`.)

```powershell
# Windows: build API + UI as the single executable at the project root
.\build.ps1 -SingleExe
```

```bash
# Or stage the API manually, then build normally (CMake embeds it)
pip install pyinstaller
python build_python_api.py
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Without an embedded API, the UI falls back to a sibling `HealthTrackerAPI`
executable or to `python -m backend.health_api` for development.

## Python API and tests

```bash
# Run API server directly
python -m backend.health_api

# Run tests
python -m unittest discover -s backend -p "test_*.py" -v
```

The standalone API listens on `127.0.0.1:8765` by default; set `HEALTH_TRACKER_PORT` to choose another port. Main endpoints:

| Method | Path | Purpose |
|---|---|---|
| GET | `/api/auth/status` | Local login state: `{"has_account": bool, "username": str}` (never credentials) |
| POST | `/api/auth/register` | Create the single local login (`{"username", "password"}`; 201, or 409 if one exists) |
| POST | `/api/auth/login` | Verify local login (401 on invalid username/password) |
| POST | `/api/auth/update` | Change username and/or password, requiring `current_password` (401 if wrong) |
| GET | `/api/dashboard` | Dashboard, profile, records, goals, achievements, and summaries (account exposed only as `has_account`/`username`) |
| GET | `/api/calendar?month=YYYY-MM` | Calendar activity by day |
| GET | `/api/report?period=day\|week\|month` | Aggregate report with chart-ready series and previous-period comparison |
| GET | `/api/report?period=custom&start=YYYY-MM-DD&end=YYYY-MM-DD` | Custom-range report (maximum ten years) |
| GET | `/api/history?q=term&limit=100&offset=0` | Search and page through health history |
| GET | `/api/archive?before=YYYY-MM-DD` | Browse records strictly before a date |
| GET | `/api/history.csv` | Export all supported history records to formula-safe CSV |
| GET | `/api/archive.csv?before=YYYY-MM-DD` | Export archived records to CSV |
| GET | `/api/backup` | Export a versioned local-data backup |
| POST | `/api/records/{weight,steps,water,exercise,sleep,meal,mood,medication,journal,appointment,blood_pressure}` | Add or update a health record |
| POST | `/api/appointments/{id}` | Edit an appointment |
| POST | `/api/appointments/{id}/delete` | Delete an appointment |
| POST | `/api/backup/restore` | Validate and restore a HealthTracker backup |
| POST | `/api/data/delete` | Clear personal data after `{"confirm": true}`; removes the automatic snapshot |
| POST | `/api/hydration` | Add water in mL |
| POST | `/api/goals` | Update daily goals |
| POST | `/api/profile` | Update profile and emergency details |
| POST | `/api/reminders` | Configure an in-app reminder |
| POST | `/api/theme` | Set `light` or `dark` appearance |
| POST | `/api/recommendations` | Request opt-in Takoyo ideas (`{"consent": true}`) |

## Platform-specific notes

### Windows
- Uses `%APPDATA%\HealthTracker\health_data.json` for data storage
- Bundled executables use `.exe` extension
- `windeployqt` required for Qt library deployment
- Python backend can be bundled with PyInstaller

### Linux
- Uses `$XDG_DATA_HOME/HealthTracker/health_data.json` or `~/.local/share/HealthTracker/health_data.json`
- AppImage recommended for distribution (includes all dependencies)
- `linuxdeployqt` can create AppImages automatically
- Python 3.10+ required (usually pre-installed)

### macOS
- Uses `~/Library/Application Support/HealthTracker/health_data.json`
- `.app` bundle required for proper distribution
- `macdeployqt` bundles Qt frameworks into the app
- Code signing and notarization recommended for distribution outside Mac App Store
- Python 3.10+ required (install via Homebrew: `brew install python@3.11`)

## Diagram

The combined algorithm and flowchart is in [`docs/healthtracker-algorithm-flowchart.png`](docs/healthtracker-algorithm-flowchart.png).

## Third-party licenses

The application dynamically links Qt 6 and includes Qt runtime libraries. The corresponding LGPLv3 and GPLv3 license texts are in `licenses/`. Qt source for the bundled version is available from the [qtbase 6.8.3 source](https://github.com/qt/qtbase/tree/6.8.3) and [qtsvg 6.8.3 source](https://github.com/qt/qtbase/tree/6.8.3). The app source and build instructions can be used to rebuild or relink the desktop application.
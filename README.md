# HealthTracker

A local-first health-tracking desktop app with a C++/Qt 6 interface and Python API. The UI keeps the original pastel dashboard style and adds tracking, charts, calendar, reports, profile, and settings views.

## Features

- Daily dashboard for steps, calories, water, sleep, heart rate, tasks, and health score.
- Responsive card grid: one column below 560 px, two columns from 560–1039 px, and three columns at 1040 px and wider. Mobile keeps compact navigation and touch-friendly actions; light and dark themes share the blue/cyan accent palette.
- Track weight, exercise, sleep times, meals, mood, medication, journal entries, and appointments.
- Set step, water, sleep, and calorie goals; log water and steps toward circular progress rings.
- BMI calculation with underweight, normal, overweight, and obese visual bands. BMI is informational and is not a diagnosis.
- Weight trend, weekly exercise, and meal-calorie distribution charts.
- Activity calendar with appointment edit/delete, daily/weekly/monthly and custom-range reports, healthy-day streaks, and four goal badges.
- PDF reports with daily activity charts and comparisons to the previous period.
- Configurable in-app water, workout, sleep, and medication reminders, plus a notification center and medication reminder popups while the app is running.
- Automatic previous-version snapshot beside the local data file, and explicit backup export/restore.
- Searchable health history, older-record archive filters, and complete CSV export of supported history records.
- Confirmed local data reset that clears profile/records and removes the automatic previous-version snapshot.
- Optional Takoyo Engine recommendations through its authenticated loopback Local API. The user must explicitly opt in for each request.

## Local data and privacy

The app does not require an account or cloud service. The Python service persists its JSON data at `%APPDATA%\HealthTracker\health_data.json` on Windows, or in the platform's user data directory elsewhere. `HEALTH_TRACKER_DATA_PATH` can override this location. A `.bak` snapshot of the previous saved version is maintained beside the data file. This file and exported backups are **not encrypted**; protect the operating-system account and device. Avoid entering information you do not want stored locally.

Authentication and password recovery are not implemented: this is a single-user local desktop app, not an account service. Emergency details are stored in the same local JSON file. Reminders are checked in-app while HealthTracker is running; they are not operating-system notifications. Smartwatch sync, social challenges, and external health-data imports are not connected.

The Profile page can search records, browse records before a selected date, export history to CSV, and permanently clear the current local profile and its automatic `.bak` snapshot after confirmation. This is a logical deletion, not a forensic secure erase; separately exported backups or operating-system/device backups are unaffected. Health information remains unencrypted. Step history is retained for the current seven-day chart, and water intake is stored as a daily total rather than individual dated events.

This release does not provide password-based accounts, encryption at rest, operating-system notifications, smartwatch/social integrations, Excel exports, yearly reports, profile-photo upload, onboarding tutorial, or user-arranged dashboard widgets. These are roadmap items, not implemented features.

### Optional Takoyo setup

Install/start Takoyo and enable its Local API. The client defaults to `http://127.0.0.1:8765`, checks `GET /health`, and sends `POST /chat` using the `local` provider and a bearer token. It refuses non-loopback URLs, never logs the token, and does not send profile, emergency, journal, or medication details. For each request, the user confirms that today's steps, water, sleep, exercise minutes, and meal count may be sent to Takoyo on this device. Recommendations are general wellness ideas, not medical advice.

Set the URL and token in the environment before launching HealthTracker:

```powershell
$env:HEALTHTRACKER_TAKOYO_URL = "http://127.0.0.1:8765"
$env:HEALTHTRACKER_TAKOYO_TOKEN = "<token from Takoyo Settings>"
.\HealthTracker-History.exe
```

The Python client can also read a recognizable Local API token field from `~/.takoyo/config.json`. `TAKOYO_CONFIG_PATH` can select an alternate config file. Missing or invalid credentials and an unavailable Takoyo service are reported in the app rather than silently replaced with mock AI output.

## Build and run

Requirements: Python 3.10+, CMake 3.16+, a C++17 compiler, and Qt 6.2+ with Widgets and Network modules.

```powershell
cmake -S . -B build -G Ninja `
  -DCMAKE_CXX_COMPILER=C:\Qt\Tools\mingw1310_64\bin\g++.exe `
  -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\mingw_64
cmake --build build --config Release
.\build\HealthTracker.exe
```

The desktop app starts its Python API on an available loopback-only port. A packaged Windows build uses its matching `HealthTrackerAPI-history.exe` from the same directory; otherwise the UI can run `python -m backend.health_api` from the source checkout. Deploy Qt runtime files with `windeployqt` before moving the UI executable.

The Windows release bundle launches `HealthTracker-History.exe` with its paired `HealthTrackerAPI-history.exe`. Keep them in the same folder alongside the included Qt runtime DLLs and plugin directories.

## Python API and tests

```powershell
python -m backend.health_api
python -m unittest discover -s backend -p "test_*.py" -v
```

The standalone API listens on `127.0.0.1:8765` by default; set `HEALTH_TRACKER_PORT` to choose another port. Main endpoints:

| Method | Path | Purpose |
|---|---|---|
| GET | `/api/dashboard` | Dashboard, profile, records, goals, achievements, and summaries |
| GET | `/api/calendar?month=YYYY-MM` | Calendar activity by day |
| GET | `/api/report?period=day\|week\|month` | Aggregate report with chart-ready series and previous-period comparison |
| GET | `/api/report?period=custom&start=YYYY-MM-DD&end=YYYY-MM-DD` | Custom-range report (maximum ten years) |
| GET | `/api/history?q=term&limit=100&offset=0` | Search and page through health history |
| GET | `/api/archive?before=YYYY-MM-DD` | Browse records strictly before a date |
| GET | `/api/history.csv` | Export all supported history records to formula-safe CSV |
| GET | `/api/archive.csv?before=YYYY-MM-DD` | Export archived records to CSV |
| GET | `/api/backup` | Export a versioned local-data backup |
| POST | `/api/records/{weight,steps,water,exercise,sleep,meal,mood,medication,journal,appointment}` | Add or update a health record |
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

## Windows API executable

The Windows app bundle includes `HealthTrackerAPI-history.exe`, a one-file build of the Python service. To package it yourself, install PyInstaller and run:

```powershell
pyinstaller --noconfirm --clean --onefile --console --name HealthTrackerAPI-history --paths . backend\health_api.py
```

## Diagram

The combined algorithm and flowchart is in [`docs/healthtracker-algorithm-flowchart.png`](docs/healthtracker-algorithm-flowchart.png).

## Third-party licenses

The Windows desktop bundle dynamically links Qt 6.8.3 and includes Qt runtime libraries. The corresponding LGPLv3 and GPLv3 license texts are in `licenses/`. Qt source for the bundled version is available from the [qtbase 6.8.3 source](https://github.com/qt/qtbase/tree/6.8.3) and [qtsvg 6.8.3 source](https://github.com/qt/qtbase/tree/6.8.3). The app source and build instructions can be used to rebuild or relink the desktop application.

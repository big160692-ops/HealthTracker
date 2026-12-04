# HealthTracker

A local health dashboard with a C++/Qt 6 desktop UI and a Python standard-library API. It starts with editable sample data; task completion and water intake update while the app is running.

## Requirements

- Python 3.10+
- CMake 3.16+
- A C++17 compiler
- Qt 6.2+ with the Widgets and Network modules

## Build and run

From the repository root:

```powershell
cmake -S . -B build -G Ninja `
  -DCMAKE_CXX_COMPILER=C:\Qt\Tools\mingw1310_64\bin\g++.exe `
  -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\mingw_64
cmake --build build --config Release
.\build\HealthTracker.exe
```

The desktop app starts its local Python API automatically and binds it to a loopback-only, available port. When `HealthTrackerAPI.exe` is beside the UI executable, it uses that bundled service; otherwise it starts the Python module from the source checkout. Deploy Qt runtime files with `windeployqt` before moving the UI executable to another machine. No account or external service is required.

## Run the API and tests independently

```powershell
python -m backend.health_api
python -m unittest discover -s backend -p "test_*.py" -v
```

The API listens on `127.0.0.1:8765` by default; set `HEALTH_TRACKER_PORT` to choose another port.

## Windows API executable

The Windows export includes `HealthTrackerAPI.exe`, a one-file executable of the Python API. Run it from the project folder to serve the local API at `http://127.0.0.1:8765`; press Ctrl+C to stop it. This service is also bundled beside the dashboard executable.

To package the API executable yourself, install PyInstaller and run this from the repository root:

```powershell
pyinstaller --noconfirm --clean --onefile --console --name HealthTrackerAPI --paths . backend\health_api.py
```

## Third-party licenses

The Windows desktop bundle dynamically links Qt 6.8.3 and includes Qt's runtime libraries. The corresponding LGPLv3 and GPLv3 license texts are in `licenses/`. Qt source for the bundled version is available from the [qtbase 6.8.3 source](https://github.com/qt/qtbase/tree/6.8.3) and [qtsvg 6.8.3 source](https://github.com/qt/qtsvg/tree/6.8.3). The app source and build instructions in this repository can be used to rebuild or relink the desktop application.

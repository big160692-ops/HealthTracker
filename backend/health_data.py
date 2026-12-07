"""Local health-tracking data, validation, persistence, and summaries."""

import csv
import io
import json
import os
import shutil
import tempfile
import uuid
from copy import deepcopy
from datetime import date, datetime, timedelta
from pathlib import Path
from threading import RLock


def _today():
    return date.today().isoformat()


def _default_data():
    today = date.today()
    steps = [
        {"day": (today - timedelta(days=6 - index)).strftime("%a"),
         "date": (today - timedelta(days=6 - index)).isoformat(),
         "count": count}
        for index, count in enumerate((6500, 4800, 9800, 5900, 7600, 3900, 6500))
    ]
    return {
        "user": {"greeting": "Good Morning", "name": "USER"},
        "profile": {
            "height_cm": 170,
            "weight_kg": 70.0,
            "blood_type": "",
            "allergies": "",
            "emergency_contact": "",
            "medical_conditions": "",
        },
        "sleep": {
            "labels": ["Nov 1", "Nov 2", "Nov 3", "Nov 4", "Nov 5"],
            "awake_hours": [12, 9, 7, 10, 4],
            "sleep_hours": [8, 8, 9, 7, 12],
        },
        "heart_rate": {"bpm": 76},
        "calories": {"burned": 600, "goal": 1200},
        "calories_date": _today(),
        "steps": {"goal": 10000, "week": steps},
        "tasks": [
            {"id": "morning-walk", "label": "10,000 Steps", "weight": 24, "done": True},
            {"id": "drink-water", "label": "Drink 2L Water", "weight": 22, "done": True},
            {"id": "take-vitamins", "label": "Take Your Vitamins", "weight": 18, "done": True},
            {"id": "stretch", "label": "Stretch for 10 Minutes", "weight": 18, "done": False},
            {"id": "evening-walk", "label": "Eat a Balanced Meal", "weight": 18, "done": False},
        ],
        "tasks_date": _today(),
        "hydration": {"intake_ml": 1600, "goal_ml": 2000},
        "hydration_date": _today(),
        "goals": {"steps": 10000, "hydration_ml": 2000, "sleep_hours": 8, "calories": 1200},
        "nutrition": [
            {"meal": "Breakfast", "description": "Oats, berries & yogurt", "calories": 380},
            {"meal": "Lunch", "description": "Grilled chicken & greens", "calories": 520},
            {"meal": "Dinner", "description": "Salmon, brown rice & greens", "calories": 610},
        ],
        "weight_records": [
            {"date": (today - timedelta(days=6 - index)).isoformat(),
             "weight_kg": round(70.8 - index * 0.1, 1)}
            for index in range(7)
        ],
        "exercise_records": [
            {"date": _today(), "name": "Walk", "duration_min": 25, "calories": 120}
        ],
        "sleep_records": [
            {"date": _today(), "sleep_hours": 7.5, "bedtime": "23:00", "wake_time": "06:30"}
        ],
        "mood_records": [],
        "meal_records": [
            {"date": _today(), "meal": "Breakfast", "description": "Oats, berries & yogurt", "calories": 380},
            {"date": _today(), "meal": "Lunch", "description": "Grilled chicken & greens", "calories": 520},
            {"date": _today(), "meal": "Dinner", "description": "Salmon, brown rice & greens", "calories": 610},
        ],
        "medications": [],
        "journal_entries": [],
        "appointments": [],
        "reminders": [
            {"id": "water", "label": "Drink water", "time": "10:00", "enabled": False},
            {"id": "workout", "label": "Move your body", "time": "17:00", "enabled": False},
            {"id": "sleep", "label": "Wind down for sleep", "time": "21:30", "enabled": False},
            {"id": "medication", "label": "Medication reminder", "time": "09:00", "enabled": False},
        ],
        "healthy_days": {},
        "theme": "light",
    }


class HealthData:
    """Owns and persists a single user's local health data."""

    RECORD_FIELDS = {
        "water": ("hydration", {"amount_ml": (1, 2000)}),
        "weight": ("weight_records", {"weight_kg": (20, 500)}),
        "exercise": ("exercise_records", {
            "duration_min": (1, 1440), "calories": (0, 10000)
        }),
        "sleep": ("sleep_records", {"sleep_hours": (0.1, 24)}),
        "mood": ("mood_records", {"mood": (1, 5)}),
        "meal": ("meal_records", {"calories": (0, 10000)}),
        "medication": ("medications", {}),
        "journal": ("journal_entries", {}),
        "appointment": ("appointments", {}),
        "steps": (None, {"count": (0, 200000)}),
    }

    def __init__(self, data_path=None):
        self._lock = RLock()
        self._path = Path(data_path) if data_path else self._default_path()
        try:
            self._path.parent.mkdir(parents=True, exist_ok=True)
            self._dashboard = json.loads(self._path.read_text(encoding="utf-8"))
            if self._validate_loaded_data():
                self._save()
        except FileNotFoundError:
            self._dashboard = _default_data()
            self._save()
        except (OSError, json.JSONDecodeError, TypeError, ValueError) as error:
            raise RuntimeError("Could not load health data from %s: %s" % (self._path, error)) from error

    @staticmethod
    def _default_path():
        override = os.environ.get("HEALTH_TRACKER_DATA_PATH")
        if override:
            return Path(override)
        if os.name == "nt":
            base = Path(os.environ.get("APPDATA", Path.home() / "AppData" / "Roaming"))
        else:
            base = Path(os.environ.get("XDG_DATA_HOME", Path.home() / ".local" / "share"))
        return base / "HealthTracker" / "health_data.json"

    def _validate_loaded_data(self):
        defaults = _default_data()
        changed = False
        if not isinstance(self._dashboard, dict):
            raise ValueError("Health data file must contain a JSON object")
        for key, value in defaults.items():
            if key not in self._dashboard:
                self._dashboard[key] = value
                changed = True
        for key in ("profile", "goals", "hydration"):
            if not isinstance(self._dashboard.get(key), dict):
                raise ValueError("Health data field %s must be an object" % key)
        self._dashboard.setdefault("hydration_date", _today())
        self._dashboard.setdefault("calories_date", _today())
        self._dashboard.setdefault("tasks_date", _today())
        for key in ("weight_records", "exercise_records", "sleep_records", "mood_records",
                    "meal_records", "medications", "journal_entries", "appointments",
                    "reminders", "tasks"):
            if not isinstance(self._dashboard.get(key), list):
                raise ValueError("Health data field %s must be a list" % key)
        for appointment in self._dashboard["appointments"]:
            if not isinstance(appointment, dict):
                raise ValueError("Appointments must contain objects")
            if not appointment.get("id"):
                appointment["id"] = str(uuid.uuid4())
                changed = True
        return changed

    def _save(self):
        self._path.parent.mkdir(parents=True, exist_ok=True)
        temporary = None
        try:
            if self._path.is_file():
                backup_temporary = None
                try:
                    with tempfile.NamedTemporaryFile(
                        mode="wb", dir=str(self._path.parent),
                        prefix=self._path.name + ".bak.", suffix=".tmp", delete=False
                    ) as backup:
                        backup_temporary = backup.name
                        with self._path.open("rb") as current:
                            shutil.copyfileobj(current, backup)
                        backup.flush()
                        os.fsync(backup.fileno())
                    os.replace(backup_temporary, str(self._path) + ".bak")
                except OSError:
                    if backup_temporary and os.path.exists(backup_temporary):
                        os.unlink(backup_temporary)
                    raise
            with tempfile.NamedTemporaryFile(
                mode="w", encoding="utf-8", dir=str(self._path.parent),
                prefix=self._path.name + ".", suffix=".tmp", delete=False
            ) as output:
                temporary = output.name
                json.dump(self._dashboard, output, ensure_ascii=False, indent=2)
                output.flush()
                os.fsync(output.fileno())
            os.replace(temporary, self._path)
        except OSError as error:
            if temporary and os.path.exists(temporary):
                os.unlink(temporary)
            raise RuntimeError("Could not save health data to %s: %s" % (self._path, error)) from error

    @staticmethod
    def _number(value, name, minimum, maximum, integer=False):
        if isinstance(value, bool) or not isinstance(value, (int, float)):
            raise ValueError("%s must be a number" % name)
        if integer and not isinstance(value, int):
            raise ValueError("%s must be a whole number" % name)
        if not minimum <= value <= maximum:
            raise ValueError("%s must be between %s and %s" % (name, minimum, maximum))
        return value

    @staticmethod
    def _text(value, name, maximum=200, required=True):
        if not isinstance(value, str):
            raise ValueError("%s must be text" % name)
        value = value.strip()
        if required and not value:
            raise ValueError("%s is required" % name)
        if len(value) > maximum:
            raise ValueError("%s must be at most %s characters" % (name, maximum))
        return value

    @staticmethod
    def _record_date(value):
        if value is None:
            return _today()
        if not isinstance(value, str):
            raise ValueError("date must use YYYY-MM-DD format")
        try:
            return date.fromisoformat(value).isoformat()
        except ValueError as error:
            raise ValueError("date must use YYYY-MM-DD format") from error

    def dashboard(self):
        """Return a detached dashboard snapshot with computed health summaries."""
        with self._lock:
            self._rollover_daily_totals()
            result = deepcopy(self._dashboard)
            today = _today()
            result["task_completion"] = self._weighted_task_completion(result["tasks"])
            result["steps"]["today"] = self._steps_for_date(result, today)
            calendar_days = self._calendar_days(result)
            result["steps"]["week"] = self._steps_week(result)
            result["steps"]["goal"] = result["goals"]["steps"]
            result["hydration"]["goal_ml"] = result["goals"]["hydration_ml"]
            result["sleep"]["today_hours"] = self._sleep_for_date(result, today)
            result["bmi"] = self._bmi(result["profile"])
            result["health_score"] = self._health_score(result, today)
            result["streak"] = self._streak(result)
            result["achievements"] = self._achievements(result, today)
            result["avatar_level"] = min(5, result["health_score"] // 20)
            result["exercise_week"] = self._exercise_week(result)
            result["calorie_distribution"] = self._calorie_distribution(result)
            result["calendar_days"] = calendar_days
            result["reminders"] = deepcopy(result["reminders"])
            result["today"] = today
            return result

    def _rollover_daily_totals(self):
        today = _today()
        changed = False
        if self._dashboard.get("hydration_date") != today:
            self._dashboard["hydration"]["intake_ml"] = 0
            self._dashboard["hydration_date"] = today
            changed = True
        if self._dashboard.get("calories_date") != today:
            self._dashboard["calories"]["burned"] = 0
            self._dashboard["calories_date"] = today
            changed = True
        if self._dashboard.get("tasks_date") != today:
            for task in self._dashboard["tasks"]:
                task["done"] = False
            self._dashboard["tasks_date"] = today
            changed = True
        if changed:
            self._save()

    @staticmethod
    def _weighted_task_completion(tasks):
        total = sum(task.get("weight", 1) for task in tasks)
        return round(sum(task.get("weight", 1) for task in tasks if task["done"]) * 100 / total) if total else 0

    def _steps_for_date(self, data, day):
        for entry in data["steps"]["week"]:
            if entry.get("date") == day:
                return entry["count"]
        return 0

    @staticmethod
    def _steps_week(data):
        stored = {item.get("date"): item for item in data["steps"]["week"]}
        result = []
        for offset in range(6, -1, -1):
            day = date.today() - timedelta(days=offset)
            entry = stored.get(day.isoformat(), {})
            result.append({
                "day": day.strftime("%a"),
                "date": day.isoformat(),
                "count": entry.get("count", 0),
            })
        return result

    @staticmethod
    def _sleep_for_date(data, day):
        entries = [item for item in data["sleep_records"] if item.get("date") == day]
        return entries[-1]["sleep_hours"] if entries else 0

    @staticmethod
    def _bmi(profile):
        height = profile.get("height_cm")
        weight = profile.get("weight_kg")
        if not height or not weight:
            return {"value": None, "category": "Not set"}
        value = round(float(weight) / ((float(height) / 100) ** 2), 1)
        category = "Underweight" if value < 18.5 else "Normal" if value < 25 else "Overweight" if value < 30 else "Obese"
        return {"value": value, "category": category}

    def _health_score(self, data, day):
        goals = data["goals"]
        exercise = sum(item["duration_min"] for item in data["exercise_records"] if item["date"] == day)
        water = data["hydration"]["intake_ml"]
        sleep = self._sleep_for_date(data, day)
        meals = [item for item in data["meal_records"] if item["date"] == day]
        components = (
            min(1, exercise / 30) * 30,
            min(1, water / max(1, goals["hydration_ml"])) * 20,
            min(1, sleep / max(1, goals["sleep_hours"])) * 25,
            min(1, len(meals) / 3) * 25,
        )
        return round(sum(components))

    def _streak(self, data):
        healthy = data.get("healthy_days", {})
        current = 0
        cursor = date.today()
        while healthy.get(cursor.isoformat(), False):
            current += 1
            cursor -= timedelta(days=1)
        best = run = 0
        previous = None
        for day in sorted(key for key, value in healthy.items() if value):
            parsed = date.fromisoformat(day)
            run = run + 1 if previous and parsed == previous + timedelta(days=1) else 1
            best = max(best, run)
            previous = parsed
        return {"current": current, "best": max(current, best)}

    def _achievements(self, data, day):
        workouts = [item for item in data["exercise_records"] if item["date"] <= day]
        sleep = self._sleep_for_date(data, day)
        today_steps = self._steps_for_date(data, day)
        water = data["hydration"]["intake_ml"]
        goals = data["goals"]
        return [
            {"id": "first-workout", "label": "First Workout", "icon": "🏆", "earned": bool(workouts)},
            {"id": "water-master", "label": "Water Master", "icon": "💧", "earned": water >= goals["hydration_ml"]},
            {"id": "ten-thousand-steps", "label": "10,000 Steps", "icon": "🚶", "earned": today_steps >= goals["steps"]},
            {"id": "sleep-champion", "label": "Sleep Champion", "icon": "😴", "earned": sleep >= goals["sleep_hours"]},
        ]

    @staticmethod
    def _exercise_week(data):
        days = [(date.today() - timedelta(days=6 - index)) for index in range(7)]
        result = []
        for day in days:
            duration = sum(item["duration_min"] for item in data["exercise_records"] if item["date"] == day.isoformat())
            result.append({"day": day.strftime("%a"), "date": day.isoformat(), "minutes": duration})
        return result

    @staticmethod
    def _calorie_distribution(data):
        meals = data["nutrition"]
        result = {}
        for item in meals:
            key = item.get("meal", "Meal")
            result[key] = result.get(key, 0) + item.get("calories", 0)
        return [{"meal": name, "calories": calories} for name, calories in result.items()]

    def _calendar_days(self, data):
        days = {}
        for record_list, kind in (
            ("exercise_records", "exercise"), ("weight_records", "weight"),
            ("sleep_records", "sleep"), ("meal_records", "meal"),
            ("mood_records", "mood"), ("medications", "medication"),
            ("journal_entries", "journal"), ("appointments", "appointment"),
        ):
            for item in data[record_list]:
                days.setdefault(item["date"], []).append(kind)
        for entry in data["steps"]["week"]:
            if entry.get("count", 0) >= data["goals"]["steps"]:
                days.setdefault(entry["date"], []).append("goal")
        for day, is_healthy in data.get("healthy_days", {}).items():
            if is_healthy:
                days.setdefault(day, []).append("healthy-day")
        return days

    def toggle_task(self, task_id):
        with self._lock:
            for task in self._dashboard["tasks"]:
                if task["id"] == task_id:
                    task["done"] = not task["done"]
                    self._save()
                    return self.dashboard()
        return None

    def add_water(self, amount_ml, day=None):
        amount_ml = self._number(amount_ml, "amount_ml", 1, 2000, integer=True)
        day = self._record_date(day)
        with self._lock:
            self._rollover_daily_totals()
            self._dashboard["hydration"]["intake_ml"] += amount_ml
            if self._dashboard["hydration"]["intake_ml"] >= self._dashboard["goals"]["hydration_ml"]:
                self._dashboard["healthy_days"][day] = True
            self._save()
            return self.dashboard()

    def add_record(self, kind, payload):
        if kind not in self.RECORD_FIELDS:
            raise ValueError("Unsupported record type")
        if not isinstance(payload, dict):
            raise ValueError("Request body must be an object")
        day = self._record_date(payload.get("date"))
        if kind == "water":
            return self.add_water(payload.get("amount_ml"), day)
        with self._lock:
            self._rollover_daily_totals()
            data = self._dashboard
            if kind == "steps":
                count = self._number(payload.get("count"), "count", 0, 200000, integer=True)
                week = data["steps"]["week"]
                entry = next((item for item in week if item.get("date") == day), None)
                if entry is None:
                    entry = {"day": date.fromisoformat(day).strftime("%a"), "date": day, "count": 0}
                    week.append(entry)
                entry["count"] = count
                if day == _today():
                    if count >= data["goals"]["steps"]:
                        data["healthy_days"][day] = True
            elif kind == "weight":
                value = self._number(payload.get("weight_kg"), "weight_kg", 20, 500)
                data["weight_records"].append({"date": day, "weight_kg": round(value, 1)})
                data["profile"]["weight_kg"] = round(value, 1)
            elif kind == "exercise":
                name = self._text(payload.get("name"), "name", 80)
                duration = self._number(payload.get("duration_min"), "duration_min", 1, 1440, integer=True)
                calories = self._number(payload.get("calories", 0), "calories", 0, 10000, integer=True)
                data["exercise_records"].append({"date": day, "name": name, "duration_min": duration, "calories": calories})
                if day == _today():
                    data["calories"]["burned"] += calories
                    data["healthy_days"][day] = True
            elif kind == "sleep":
                hours = self._number(payload.get("sleep_hours"), "sleep_hours", 0.1, 24)
                bedtime = self._text(payload.get("bedtime", ""), "bedtime", 5, required=False)
                wake_time = self._text(payload.get("wake_time", ""), "wake_time", 5, required=False)
                data["sleep_records"].append({"date": day, "sleep_hours": round(hours, 1), "bedtime": bedtime, "wake_time": wake_time})
                if hours >= data["goals"]["sleep_hours"]:
                    data["healthy_days"][day] = True
            elif kind == "mood":
                mood = self._number(payload.get("mood"), "mood", 1, 5, integer=True)
                note = self._text(payload.get("note", ""), "note", 500, required=False)
                data["mood_records"].append({"date": day, "mood": mood, "note": note})
            elif kind == "meal":
                meal = self._text(payload.get("meal"), "meal", 40)
                description = self._text(payload.get("description", ""), "description", 200, required=False)
                calories = self._number(payload.get("calories"), "calories", 0, 10000, integer=True)
                record = {"date": day, "meal": meal, "description": description, "calories": calories}
                data["meal_records"].append(record)
                data["nutrition"].append({key: record[key] for key in ("meal", "description", "calories")})
                data["healthy_days"][day] = True
            elif kind == "medication":
                name = self._text(payload.get("name"), "name", 80)
                dose = self._text(payload.get("dose", ""), "dose", 80, required=False)
                taken = payload.get("taken", False)
                if not isinstance(taken, bool):
                    raise ValueError("taken must be true or false")
                data["medications"].append({"date": day, "name": name, "dose": dose, "taken": taken})
            elif kind == "journal":
                entry = self._text(payload.get("entry"), "entry", 5000)
                data["journal_entries"].append({"date": day, "entry": entry})
            elif kind == "appointment":
                title = self._text(payload.get("title"), "title", 120)
                when = self._text(payload.get("time", ""), "time", 40, required=False)
                notes = self._text(payload.get("notes", ""), "notes", 500, required=False)
                data["appointments"].append({
                    "id": str(uuid.uuid4()), "date": day,
                    "title": title, "time": when, "notes": notes
                })
            self._save()
            return self.dashboard()

    def update_goals(self, payload):
        limits = {
            "steps": (1, 100000), "hydration_ml": (250, 10000),
            "sleep_hours": (1, 24), "calories": (1, 15000),
        }
        if not isinstance(payload, dict) or not payload:
            raise ValueError("At least one goal is required")
        updates = {}
        for key, value in payload.items():
            if key not in limits:
                raise ValueError("Unknown goal: %s" % key)
            updates[key] = self._number(
                value, key, *limits[key], integer=key != "sleep_hours"
            )
        with self._lock:
            self._dashboard["goals"].update(updates)
            self._save()
            return self.dashboard()

    def update_profile(self, payload):
        if not isinstance(payload, dict) or not payload:
            raise ValueError("At least one profile field is required")
        limits = {"height_cm": (80, 250), "weight_kg": (20, 500)}
        text_fields = {
            "name": 80, "blood_type": 10, "allergies": 500,
            "emergency_contact": 120, "medical_conditions": 1000,
        }
        updates = {}
        for key, value in payload.items():
            if key in limits:
                updates[key] = self._number(value, key, *limits[key])
            elif key in text_fields:
                updates[key] = self._text(value, key, text_fields[key], required=False)
            else:
                raise ValueError("Unknown profile field: %s" % key)
        with self._lock:
            profile = self._dashboard["profile"]
            profile.update(updates)
            if "name" in updates:
                self._dashboard["user"]["name"] = updates["name"] or "USER"
            self._save()
            return self.dashboard()

    def update_reminder(self, payload):
        if not isinstance(payload, dict):
            raise ValueError("Request body must be an object")
        reminder_id = self._text(payload.get("id"), "id", 40)
        time_value = self._text(payload.get("time"), "time", 5)
        try:
            datetime.strptime(time_value, "%H:%M")
        except ValueError as error:
            raise ValueError("time must use HH:MM format") from error
        enabled = payload.get("enabled")
        if not isinstance(enabled, bool):
            raise ValueError("enabled must be true or false")
        with self._lock:
            for reminder in self._dashboard["reminders"]:
                if reminder["id"] == reminder_id:
                    reminder["time"] = time_value
                    reminder["enabled"] = enabled
                    self._save()
                    return self.dashboard()
        raise ValueError("Unknown reminder")

    def set_theme(self, theme):
        if theme not in ("light", "dark"):
            raise ValueError("theme must be light or dark")
        with self._lock:
            self._dashboard["theme"] = theme
            self._save()
            return self.dashboard()

    def report(self, period="week", day=None, start=None, end=None):
        with self._lock:
            data = self._dashboard
            if period == "custom":
                if start is None or end is None:
                    raise ValueError("custom reports require start and end dates")
                start = self._record_date(start)
                end = self._record_date(end)
                if end < start:
                    raise ValueError("end date must be on or after start date")
                if (date.fromisoformat(end) - date.fromisoformat(start)).days > 3650:
                    raise ValueError("report range cannot exceed 10 years")
                period = "custom"
            elif period == "day":
                start = self._record_date(day)
                end = start
            elif period in ("week", "month"):
                end_date = date.today()
                start_date = end_date - timedelta(days=6 if period == "week" else 29)
                start, end = start_date.isoformat(), end_date.isoformat()
            else:
                raise ValueError("period must be day, week, or month")
            start_date = date.fromisoformat(start)
            end_date = date.fromisoformat(end)
            days = [
                (start_date + timedelta(days=offset)).isoformat()
                for offset in range((end_date - start_date).days + 1)
            ]
            exercises = [item for item in data["exercise_records"] if start <= item["date"] <= end]
            weights = sorted(
                (item for item in data["weight_records"] if start <= item["date"] <= end),
                key=lambda item: item["date"],
            )
            sleeps = [item for item in data["sleep_records"] if start <= item["date"] <= end]
            meals = [item for item in data["meal_records"] if start <= item["date"] <= end]
            steps = [
                item for item in data["steps"]["week"]
                if start <= item.get("date", "") <= end
            ]
            previous_days = (end_date - start_date).days + 1
            previous_end = start_date - timedelta(days=1)
            previous_start = previous_end - timedelta(days=previous_days - 1)
            previous_exercises = [
                item for item in data["exercise_records"]
                if previous_start.isoformat() <= item["date"] <= previous_end.isoformat()
            ]
            previous_weights = sorted(
                (item for item in data["weight_records"]
                 if previous_start.isoformat() <= item["date"] <= previous_end.isoformat()),
                key=lambda item: item["date"],
            )
            exercise_by_day = {
                day: sum(item["duration_min"] for item in exercises if item["date"] == day)
                for day in days
            }
            sleep_by_day = {
                day: self._sleep_for_date(data, day) for day in days
            }
            weight_by_day = {}
            for item in weights:
                weight_by_day[item["date"]] = item["weight_kg"]
            steps_by_day = {
                day: next((item["count"] for item in steps if item.get("date") == day), 0)
                for day in days
            }
            return {
                "period": period, "start": start, "end": end,
                "exercise_sessions": len(exercises),
                "exercise_minutes": sum(item["duration_min"] for item in exercises),
                "exercise_calories": sum(item["calories"] for item in exercises),
                "average_sleep_hours": round(sum(item["sleep_hours"] for item in sleeps) / len(sleeps), 1) if sleeps else 0,
                "weight_change_kg": round(weights[-1]["weight_kg"] - weights[0]["weight_kg"], 1) if len(weights) > 1 else 0,
                "meals_logged": len(meals),
                "water_ml_today": data["hydration"]["intake_ml"] if end == _today() else 0,
                "steps_total": sum(item["count"] for item in steps),
                "comparison": {
                    "exercise_minutes_change": sum(item["duration_min"] for item in exercises)
                        - sum(item["duration_min"] for item in previous_exercises),
                    "weight_change_kg": round(
                        (weights[-1]["weight_kg"] - weights[0]["weight_kg"] if len(weights) > 1 else 0)
                        - (previous_weights[-1]["weight_kg"] - previous_weights[0]["weight_kg"]
                           if len(previous_weights) > 1 else 0), 1
                    ),
                    "previous_start": previous_start.isoformat(),
                    "previous_end": previous_end.isoformat(),
                },
                "chart": {
                    "dates": days,
                    "exercise_minutes": exercise_by_day,
                    "sleep_hours": sleep_by_day,
                    "weight_kg": weight_by_day,
                    "steps": steps_by_day,
                },
                "health_score": self.dashboard()["health_score"],
                "streak": self.dashboard()["streak"],
            }

    def update_appointment(self, appointment_id, payload):
        if not isinstance(payload, dict) or not payload:
            raise ValueError("At least one appointment field is required")
        allowed = {"title", "date", "time", "notes"}
        if set(payload) - allowed:
            raise ValueError("Unknown appointment field")
        updates = {}
        if "title" in payload:
            updates["title"] = self._text(payload["title"], "title", 120)
        if "date" in payload:
            updates["date"] = self._record_date(payload["date"])
        if "time" in payload:
            updates["time"] = self._text(payload["time"], "time", 40, required=False)
        if "notes" in payload:
            updates["notes"] = self._text(payload["notes"], "notes", 500, required=False)
        with self._lock:
            appointment = next(
                (item for item in self._dashboard["appointments"]
                 if item.get("id") == appointment_id), None
            )
            if appointment is None:
                raise ValueError("Unknown appointment")
            appointment.update(updates)
            self._save()
            return self.dashboard()

    def delete_appointment(self, appointment_id):
        with self._lock:
            appointments = self._dashboard["appointments"]
            original_length = len(appointments)
            self._dashboard["appointments"] = [
                item for item in appointments if item.get("id") != appointment_id
            ]
            if len(self._dashboard["appointments"]) == original_length:
                raise ValueError("Unknown appointment")
            self._save()
            return self.dashboard()

    def history(self, query="", before=None, start=None, end=None, limit=100, offset=0):
        query = self._text(query, "query", 120, required=False)
        if before is not None:
            before = self._record_date(before)
        if start is not None:
            start = self._record_date(start)
        if end is not None:
            end = self._record_date(end)
        if start and end and start > end:
            raise ValueError("start must be on or before end")
        limit = self._number(limit, "limit", 1, 500, integer=True)
        offset = self._number(offset, "offset", 0, 100000, integer=True)

        with self._lock:
            self._rollover_daily_totals()
            sources = (
                ("weight", "weight_records"),
                ("exercise", "exercise_records"),
                ("sleep", "sleep_records"),
                ("meal", "meal_records"),
                ("mood", "mood_records"),
                ("medication", "medications"),
                ("journal", "journal_entries"),
                ("appointment", "appointments"),
                ("steps", "steps.week"),
            )
            records = []
            for kind, field in sources:
                source = self._dashboard["steps"]["week"] if field == "steps.week" else self._dashboard[field]
                for index, record in enumerate(source):
                    day = self._record_date(record.get("date"))
                    if before and day >= before:
                        continue
                    if start and day < start:
                        continue
                    if end and day > end:
                        continue
                    summary = self._history_summary(kind, record)
                    if query and query.casefold() not in (kind + " " + summary).casefold():
                        continue
                    records.append({
                        "id": str(record.get("id") or "%s-%s-%s" % (kind, day, index)),
                        "date": day,
                        "kind": kind,
                        "summary": summary,
                        "details": json.dumps(record, ensure_ascii=False, sort_keys=True),
                    })

            today = _today()
            for kind, field, summary in (
                ("water", "hydration", "Water intake: %s mL" % self._dashboard["hydration"]["intake_ml"]),
                ("calories", "calories", "Calories burned: %s kcal" % self._dashboard["calories"]["burned"]),
            ):
                day = self._dashboard.get(
                    "hydration_date" if field == "hydration" else "calories_date", today
                )
                value = self._dashboard[field]["intake_ml" if field == "hydration" else "burned"]
                if value <= 0 or (before and day >= before):
                    continue
                if (start and day < start) or (end and day > end):
                    continue
                if query and query.casefold() not in (kind + " " + summary).casefold():
                    continue
                records.append({
                    "id": "%s-%s" % (kind, day),
                    "date": day,
                    "kind": kind,
                    "summary": summary,
                    "details": json.dumps({
                        "date": day,
                        "intake_ml" if field == "hydration" else "burned":
                            self._dashboard[field]["intake_ml" if field == "hydration" else "burned"],
                    }, sort_keys=True),
                })

            records.sort(key=lambda item: (item["date"], item["kind"], item["id"]), reverse=True)
            return {
                "items": records[offset:offset + limit],
                "total": len(records),
                "limit": limit,
                "offset": offset,
                "has_more": offset + limit < len(records),
            }

    @staticmethod
    def _history_summary(kind, record):
        if kind == "weight":
            return "Weight: %s kg" % record.get("weight_kg", "")
        if kind == "exercise":
            return "%s · %s min · %s kcal" % (
                record.get("name", "Exercise"), record.get("duration_min", 0),
                record.get("calories", 0),
            )
        if kind == "sleep":
            return "Sleep: %s hours" % record.get("sleep_hours", "")
        if kind == "meal":
            return "%s · %s kcal · %s" % (
                record.get("meal", "Meal"), record.get("calories", 0),
                record.get("description", ""),
            )
        if kind == "mood":
            return "Mood: %s/5 · %s" % (record.get("mood", ""), record.get("note", ""))
        if kind == "medication":
            return "%s · %s · %s" % (
                record.get("name", "Medication"), record.get("dose", ""),
                "taken" if record.get("taken") else "not taken",
            )
        if kind == "journal":
            return str(record.get("entry", ""))[:240]
        if kind == "appointment":
            return "%s · %s · %s" % (
                record.get("title", "Appointment"), record.get("time", ""),
                record.get("notes", ""),
            )
        if kind == "steps":
            return "Steps: %s" % record.get("count", 0)
        return kind

    def export_history_csv(self, query="", before=None, start=None, end=None):
        records = []
        offset = 0
        while True:
            page = self.history(
                query=query, before=before, start=start, end=end,
                limit=500, offset=offset,
            )
            records.extend(page["items"])
            if not page["has_more"]:
                break
            offset += page["limit"]

        def csv_cell(value):
            text = str(value)
            if text.lstrip(" \t\r\n").startswith(("=", "+", "-", "@")):
                return "'" + text
            return text

        output = io.StringIO(newline="")
        writer = csv.writer(output)
        writer.writerow(("date", "type", "record", "details"))
        for item in records:
            writer.writerow(tuple(
                csv_cell(item[key]) for key in ("date", "kind", "summary", "details")
            ))
        return output.getvalue().encode("utf-8-sig")

    def export_backup(self):
        with self._lock:
            return {
                "format": "healthtracker-backup",
                "version": 1,
                "created_at": datetime.now().astimezone().isoformat(),
                "data": deepcopy(self._dashboard),
            }

    @staticmethod
    def _empty_data():
        data = _default_data()
        data["user"]["name"] = "USER"
        data["profile"].update({
            "height_cm": None,
            "weight_kg": None,
            "blood_type": "",
            "allergies": "",
            "emergency_contact": "",
            "medical_conditions": "",
        })
        data["sleep"].update({"labels": [], "awake_hours": [], "sleep_hours": []})
        data["heart_rate"]["bpm"] = None
        data["calories"]["burned"] = 0
        data["steps"]["week"] = [
            {"day": (date.today() - timedelta(days=6 - index)).strftime("%a"),
             "date": (date.today() - timedelta(days=6 - index)).isoformat(), "count": 0}
            for index in range(7)
        ]
        data["hydration"]["intake_ml"] = 0
        data["nutrition"] = []
        data["weight_records"] = []
        data["exercise_records"] = []
        data["sleep_records"] = []
        data["mood_records"] = []
        data["meal_records"] = []
        data["medications"] = []
        data["journal_entries"] = []
        data["appointments"] = []
        data["healthy_days"] = {}
        for task in data["tasks"]:
            task["done"] = False
        for reminder in data["reminders"]:
            reminder["enabled"] = False
        return data

    def delete_all_data(self, confirmed):
        if confirmed is not True:
            raise ValueError("Explicit confirmation is required to delete health data")
        with self._lock:
            previous = self._dashboard
            self._dashboard = self._empty_data()
            try:
                self._save()
            except RuntimeError:
                self._dashboard = previous
                raise
            backup_path = Path(str(self._path) + ".bak")
            try:
                backup_path.unlink(missing_ok=True)
            except OSError as error:
                raise RuntimeError(
                    "Health data was cleared, but the previous snapshot could not be removed: %s"
                    % error
                ) from error
            return self.dashboard()

    def restore_backup(self, payload):
        if not isinstance(payload, dict):
            raise ValueError("File is not a HealthTracker backup")
        if payload.get("format") == "healthtracker-backup":
            if payload.get("version") != 1 or not isinstance(payload.get("data"), dict):
                raise ValueError("Unsupported or invalid HealthTracker backup")
            source = payload["data"]
        elif all(key in payload for key in ("user", "profile", "goals", "tasks")):
            source = payload
        else:
            raise ValueError("File is not a HealthTracker backup")
        candidate = deepcopy(source)
        validator = object.__new__(HealthData)
        validator._dashboard = candidate
        validator._validate_loaded_data()
        with self._lock:
            previous = self._dashboard
            self._dashboard = candidate
            try:
                self._save()
            except RuntimeError:
                self._dashboard = previous
                raise
            return self.dashboard()

    def calendar(self, month=None):
        if month is None:
            month = date.today().strftime("%Y-%m")
        if not isinstance(month, str):
            raise ValueError("month must use YYYY-MM format")
        try:
            start = date.fromisoformat(month + "-01")
        except ValueError as error:
            raise ValueError("month must use YYYY-MM format") from error
        with self._lock:
            data = self.dashboard()
            return {
                "month": month,
                "days": {
                    day: kinds for day, kinds in data["calendar_days"].items()
                    if day.startswith(month)
                },
            }

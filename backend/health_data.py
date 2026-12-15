"""Local health-tracking data, validation, persistence, and summaries."""

import csv
import hashlib
import hmac
import io
import json
import os
import secrets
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
        "account": None,
        "user": {"greeting": "Good Morning", "name": "USER"},
        "profile": {
            "height_cm": 170,
            "weight_kg": 70.0,
            "age": None,
            "hobbies": [],
            "bio": "",
            "avatar_color": "blue",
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
        "hourly_steps": [
            {"date": today.isoformat(), "hour": hour, "count": count}
            for hour, count in enumerate((
                0, 0, 0, 0, 0, 20, 180, 400, 520, 430, 380, 460,
                540, 420, 360, 480, 560, 420, 540, 380, 240, 120, 50, 0,
            ))
        ],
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
        "blood_pressure_records": [
            {"date": (today - timedelta(days=days_ago)).isoformat(),
             "systolic": systolic, "diastolic": diastolic,
             "category": HealthData.blood_pressure_category(systolic, diastolic)}
            for days_ago, systolic, diastolic in (
                (4, 124, 78), (3, 121, 80), (2, 128, 82), (1, 122, 79), (0, 118, 76)
            )
        ],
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
        "blood_pressure": ("blood_pressure_records", {
            "systolic": (50, 260), "diastolic": (40, 180)
        }),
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
        account = self._dashboard.get("account")
        if account is not None and not (
            isinstance(account, dict)
            and isinstance(account.get("username"), str) and account["username"]
            and isinstance(account.get("salt"), str) and account["salt"]
            and isinstance(account.get("password_hash"), str) and account["password_hash"]
        ):
            # Missing/invalid credentials (e.g. an older backup without a
            # password) mean the user registers a fresh login on next launch.
            self._dashboard["account"] = None
            changed = True
        for key, value in defaults["profile"].items():
            if key not in self._dashboard["profile"]:
                self._dashboard["profile"][key] = deepcopy(value)
                changed = True
        if not isinstance(self._dashboard["profile"].get("hobbies"), list):
            self._dashboard["profile"]["hobbies"] = []
            changed = True
        age = self._dashboard["profile"].get("age")
        if age is not None and (isinstance(age, bool) or not isinstance(age, int)
                                or not 5 <= age <= 120):
            self._dashboard["profile"]["age"] = None
            changed = True
        self._dashboard.setdefault("hydration_date", _today())
        self._dashboard.setdefault("calories_date", _today())
        self._dashboard.setdefault("tasks_date", _today())
        for key in ("weight_records", "exercise_records", "sleep_records", "mood_records",
                    "meal_records", "medications", "journal_entries", "appointments",
                    "reminders", "tasks", "blood_pressure_records", "hourly_steps"):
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
            # Never expose the password hash/salt in snapshots.
            result["account"] = self._public_account(result.get("account"))
            today = _today()
            result["task_completion"] = self._weighted_task_completion(result["tasks"])
            result["steps"]["today"] = self._steps_for_date(result, today)
            calendar_days = self._calendar_days(result)
            result["steps"]["week"] = self._steps_week(result)
            result["steps"]["goal"] = result["goals"]["steps"]
            result["steps"]["week_total"] = sum(
                entry["count"] for entry in result["steps"]["week"]
            )
            result["steps"]["week_average"] = round(result["steps"]["week_total"] / 7)
            result["steps"]["day"] = self._steps_day(result, today)
            result["steps"]["day_blocks"] = self._steps_day_blocks(result["steps"]["day"])
            result["steps"]["day_total"] = sum(
                entry["count"] for entry in result["steps"]["day"]
            )
            result["blood_pressure"] = self._blood_pressure_summary(result, today)
            result["hydration"]["goal_ml"] = result["goals"]["hydration_ml"]
            result["sleep"]["today_hours"] = self._sleep_for_date(result, today)
            result["bmi"] = self._bmi(result["profile"])
            result["health_score"] = self._health_score(result, today)
            result["streak"] = self._streak(result)
            result["achievements"] = self._achievements(result, today)
            result["avatar_level"] = min(5, result["health_score"] // 20)
            result["profile"]["complete"] = self._profile_complete(result)
            result["personal_recommendations"] = self._personal_recommendations(result, today)
            result["recommendations_note"] = (
                "General wellness guidance based on your profile — not medical advice."
            )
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
                "label": (
                    "Today" if offset == 0 else "Yesterday" if offset == 1
                    else day.strftime("%a")
                ),
                "date": day.isoformat(),
                "count": entry.get("count", 0),
                "current": offset == 0,
            })
        return result

    @staticmethod
    def _hour_label(hour):
        suffix = "AM" if hour % 24 < 12 else "PM"
        return "%d %s" % (hour % 12 or 12, suffix)

    @classmethod
    def _steps_day(cls, data, day):
        """Today's steps per hour (24 entries); zeros until hourly steps are logged."""
        stored = {
            item.get("hour"): item.get("count", 0)
            for item in data.get("hourly_steps", [])
            if item.get("date") == day
        }
        return [
            {
                "hour": hour,
                "label": cls._hour_label(hour),
                "axis_label": cls._hour_label(hour),
                "day": cls._hour_label(hour),
                "date": day,
                "count": stored.get(hour, 0),
                "current": hour == datetime.now().hour,
            }
            for hour in range(24)
        ]

    @classmethod
    def _steps_day_blocks(cls, day_entries):
        """Today aggregated into eight 3-hour blocks for the daily steps chart."""
        current_hour = datetime.now().hour
        blocks = []
        for start in range(0, 24, 3):
            end = start + 3
            blocks.append({
                "hour": start,
                "label": "%s–%s" % (
                    cls._hour_label(start),
                    "12 AM" if end == 24 else cls._hour_label(end),
                ),
                "axis_label": cls._hour_label(start),
                "day": cls._hour_label(start),
                "count": sum(entry["count"] for entry in day_entries[start:end]),
                "current": start <= current_hour < end,
            })
        return blocks

    @staticmethod
    def _rescale_hourly_steps(data, day, total):
        """Scale a date's hourly steps proportionally to a newly set daily total."""
        records = [
            item for item in data.get("hourly_steps", [])
            if item.get("date") == day
        ]
        current = sum(item.get("count", 0) for item in records)
        if not records or current <= 0:
            return
        if total == 0:
            for item in records:
                item["count"] = 0
            return
        bases, remainders = [], []
        for item in records:
            numerator = total * item.get("count", 0)
            bases.append(numerator // current)
            remainders.append(numerator % current)
        leftover = total - sum(bases)
        order = sorted(range(len(records)), key=lambda i: remainders[i], reverse=True)
        for index in order[:leftover]:
            bases[index] += 1
        for item, count in zip(records, bases):
            item["count"] = count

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

    @staticmethod
    def _profile_complete(data):
        profile = data.get("profile", {})
        name = str(data.get("user", {}).get("name", "")).strip()
        return bool(
            name and name.upper() != "USER"
            and isinstance(profile.get("age"), int)
            and profile.get("height_cm")
            and profile.get("weight_kg")
        )

    @staticmethod
    def _age_band(age):
        if not isinstance(age, int) or isinstance(age, bool):
            return "adult"
        if age < 13:
            return "child"
        if age < 18:
            return "teen"
        if age >= 65:
            return "older adult"
        return "adult"

    @classmethod
    def _personal_recommendations(cls, data, today):
        """Rule-based wellness suggestions tailored to age, hobbies, and recent data."""
        profile = data.get("profile", {})
        age = profile.get("age")
        band = cls._age_band(age)
        hobbies = [str(h) for h in profile.get("hobbies", []) if str(h).strip()]
        hobby_text = ", ".join(hobbies)
        recommendations = []

        def add(area, title, detail, level):
            recommendations.append({
                "area": area, "title": title, "detail": detail, "level": level,
            })

        if not cls._profile_complete(data):
            add("Profile", "Complete your profile",
                "Add your name, age, height, weight, and hobbies so recommendations "
                "can be tailored to you.", "attention")

        # Steps: age-banded daily range vs. this week's average.
        targets = {
            "child": (10000, "10,000+"), "teen": (10000, "10,000+"),
            "adult": (8000, "8,000–10,000"), "older adult": (6000, "6,000–8,000"),
        }
        low, target_text = targets[band]
        week_average = data.get("steps", {}).get("week_average", 0)
        if week_average >= low:
            level, verdict = "good", "Your weekly average is in range."
        elif week_average >= low * 0.7:
            level, verdict = "watch", "You're close — a little more daily movement gets you there."
        else:
            level, verdict = "attention", "Try adding a 20-minute walk (~2,000 steps) on most days."
        hobby_hint = ""
        lowered = hobby_text.lower()
        if any(word in lowered for word in ("walk", "hik", "run", "jog", "danc")):
            hobby_hint = " Your %s hobby counts — build walks into it." % hobby_text
        add("Steps", "Steps: aim for %s/day" % target_text,
            "%s Week average is %s steps for %s %s.%s" % (
                verdict, format(week_average, ","), "an" if band[0] in "aeiou" else "a",
                band, hobby_hint), level)

        # Workout: weekly minutes vs. guideline, activities matched to hobbies.
        week_start = (date.fromisoformat(today) - timedelta(days=6)).isoformat()
        minutes = sum(
            item.get("duration_min", 0)
            for item in data.get("exercise_records", [])
            if item.get("date", "") >= week_start
        )
        minute_target = 420 if band == "child" else 300 if band == "teen" else 150
        activities = {
            "run": "running", "jog": "jogging", "swim": "swimming",
            "cycl": "cycling", "bik": "cycling", "yoga": "yoga",
            "gym": "strength training", "weight": "strength training",
            "lift": "strength training", "walk": "brisk walking",
            "hik": "hiking", "danc": "dancing", "soccer": "soccer",
            "football": "football", "basket": "basketball", "tennis": "tennis",
        }
        matched = []
        for keyword, activity in activities.items():
            if keyword in lowered and activity not in matched:
                matched.append(activity)
        if band == "older adult":
            intensity = "Keep it low-impact and moderate (comfortable walking pace, "
            if matched:
                intensity += "cycling, swimming, or yoga fit well"
            else:
                intensity += "walking, cycling, swimming, or yoga are good options"
            intensity += ")."
        elif band in ("child", "teen"):
            intensity = "Active play and sports count toward the daily total."
        else:
            intensity = "Mix moderate cardio with strength work on 2 days."
        if matched:
            workout_detail = "Based on your hobbies (%s), try %s. %s" % (
                hobby_text, " or ".join(matched[:3]), intensity)
        else:
            workout_detail = intensity + (
                " Add a hobby you enjoy — walking, cycling, swimming, or yoga — "
                "to make the routine stick." if not hobbies else
                " Your hobbies (%s) are a great base to build sessions around."
                % hobby_text)
        if minutes >= minute_target:
            workout_level = "good"
        elif minutes >= minute_target * 0.5:
            workout_level = "watch"
        else:
            workout_level = "attention"
        add("Workout", "Workout: %s of %s min/week" % (
                format(minutes, ","), format(minute_target, ",")),
            "%s This week you've logged %s exercise minutes." % (
                workout_detail, format(minutes, ",")), workout_level)

        # Heart rate: resting range + estimated max from age.
        bpm = data.get("heart_rate", {}).get("bpm")
        if bpm is None:
            add("Heart Rate", "Heart rate not logged",
                "Log your resting heart rate to see how it compares with the "
                "typical 60–100 bpm range.", "watch")
        else:
            level = "good" if 60 <= bpm <= 100 else "watch"
            max_detail = ""
            if isinstance(age, int) and not isinstance(age, bool):
                max_detail = " Estimated max heart rate for age %d is ~%d bpm; " \
                    "moderate effort feels like you can talk in short sentences." % (
                        age, 220 - age)
            add("Heart Rate", "Resting heart rate: %s bpm" % bpm,
                "%s%s Fitness, caffeine, stress, and medication can all shift "
                "this number." % (
                    "Within the typical 60–100 bpm resting range."
                    if level == "good" else "Outside the typical 60–100 bpm resting range.",
                    max_detail), level)

        # Blood pressure: latest category.
        pressure = data.get("blood_pressure", {})
        category = pressure.get("category", "")
        if pressure.get("systolic") is None or not category:
            add("Blood Pressure", "Blood pressure not logged",
                "Log a reading to track your blood pressure category over the week.",
                "watch")
        else:
            levels = {
                "Normal": "good", "Elevated": "watch", "Stage 1": "watch",
                "Stage 2": "attention", "Hypertensive crisis": "attention",
            }
            detail = "Latest reading %s/%s mmHg (%s)." % (
                pressure["systolic"], pressure["diastolic"], category)
            if category in ("Stage 2", "Hypertensive crisis"):
                detail += " Please contact a healthcare professional promptly."
            elif category == "Stage 1":
                detail += " Regular movement, less salt, and rechecking soon can help."
            elif category == "Elevated":
                detail += " Keep up activity and recheck at your next reading."
            else:
                detail += " Keep up the routine that's working."
            add("Blood Pressure", "Blood pressure: %s" % category, detail,
                levels.get(category, "watch"))

        # Sleep: today's hours vs. age-band guide.
        sleep_ranges = {
            "child": (9, 12), "teen": (8, 10), "adult": (7, 9), "older adult": (7, 8),
        }
        low_hours, high_hours = sleep_ranges[band]
        slept = data.get("sleep", {}).get("today_hours", 0) or 0
        if slept >= low_hours:
            sleep_level = "good"
        elif slept > 0:
            sleep_level = "watch"
        else:
            sleep_level = "attention"
        add("Sleep", "Sleep: %s-%g hours for %s" % (
                low_hours, high_hours, band),
            "You logged %s hours today. A consistent wind-down routine and "
            "regular wake time help most." % (
                ("%g" % slept) if slept else "no sleep yet"), sleep_level)
        return recommendations

    @staticmethod
    def blood_pressure_category(systolic, diastolic):
        """General screening category for a reading; not a diagnosis."""
        if systolic > 180 or diastolic > 120:
            return "Hypertensive crisis"
        if systolic >= 140 or diastolic >= 90:
            return "Stage 2"
        if systolic >= 130 or diastolic >= 80:
            return "Stage 1"
        if systolic >= 120:
            return "Elevated"
        return "Normal"

    @classmethod
    def _blood_pressure_summary(cls, data, today):
        records = sorted(
            data.get("blood_pressure_records", []),
            key=lambda item: item.get("date", ""),
        )
        week_start = (date.fromisoformat(today) - timedelta(days=6)).isoformat()
        week_records = [item for item in records if item.get("date", "") >= week_start]
        latest_by_day = {}
        for item in week_records:
            latest_by_day[item["date"]] = item
        week = []
        for offset in range(6, -1, -1):
            day_date = date.fromisoformat(today) - timedelta(days=offset)
            item = latest_by_day.get(day_date.isoformat())
            if item is None:
                week.append({
                    "day": day_date.strftime("%a"), "date": day_date.isoformat(),
                    "systolic": None, "diastolic": None, "category": "Not recorded",
                })
            else:
                week.append({
                    "day": day_date.strftime("%a"), "date": day_date.isoformat(),
                    "systolic": item["systolic"], "diastolic": item["diastolic"],
                    "category": cls.blood_pressure_category(
                        item["systolic"], item["diastolic"]
                    ),
                })
        latest = records[-1] if records else None
        today_readings = [item for item in records if item.get("date") == today]
        return {
            "systolic": latest["systolic"] if latest else None,
            "diastolic": latest["diastolic"] if latest else None,
            "category": (
                cls.blood_pressure_category(latest["systolic"], latest["diastolic"])
                if latest else "Not recorded"
            ),
            "date": latest["date"] if latest else None,
            "pulse": latest.get("pulse") if latest else None,
            "readings_today": len(today_readings),
            "readings_week": len(week_records),
            "average_systolic": (
                round(sum(item["systolic"] for item in week_records) / len(week_records))
                if week_records else None
            ),
            "average_diastolic": (
                round(sum(item["diastolic"] for item in week_records) / len(week_records))
                if week_records else None
            ),
            "week": week,
        }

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
            ("blood_pressure_records", "blood_pressure"),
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
                add_to_existing = payload.get("add", False)
                if not isinstance(add_to_existing, bool):
                    raise ValueError("add must be true or false")
                week = data["steps"]["week"]
                entry = next((item for item in week if item.get("date") == day), None)
                if entry is None:
                    entry = {"day": date.fromisoformat(day).strftime("%a"), "date": day, "count": 0}
                    week.append(entry)
                if payload.get("hour") is not None:
                    # Log steps for one hour of the day; the daily total moves by
                    # the same delta so the daily and weekly charts agree.
                    hour = self._number(payload.get("hour"), "hour", 0, 23, integer=True)
                    hourly = data.setdefault("hourly_steps", [])
                    record = next(
                        (item for item in hourly
                         if item.get("date") == day and item.get("hour") == hour),
                        None,
                    )
                    if record is None:
                        record = {"date": day, "hour": hour, "count": 0}
                        hourly.append(record)
                    new_hour_count = record["count"] + count if add_to_existing else count
                    if new_hour_count > 200000:
                        raise ValueError("count must be between 0 and 200000")
                    new_total = entry["count"] + (new_hour_count - record["count"])
                    if not 0 <= new_total <= 200000:
                        raise ValueError("count must be between 0 and 200000")
                    record["count"] = new_hour_count
                    entry["count"] = new_total
                elif add_to_existing:
                    new_count = entry["count"] + count
                    if new_count > 200000:
                        raise ValueError("count must be between 0 and 200000")
                    entry["count"] = new_count
                    self._rescale_hourly_steps(data, day, new_count)
                else:
                    entry["count"] = count
                    self._rescale_hourly_steps(data, day, count)
                if entry["count"] >= data["goals"]["steps"]:
                    data["healthy_days"][day] = True
            elif kind == "blood_pressure":
                systolic = self._number(payload.get("systolic"), "systolic", 50, 260, integer=True)
                diastolic = self._number(payload.get("diastolic"), "diastolic", 40, 180, integer=True)
                if systolic <= diastolic:
                    raise ValueError("systolic must be greater than diastolic")
                record = {
                    "date": day, "systolic": systolic, "diastolic": diastolic,
                    "category": self.blood_pressure_category(systolic, diastolic),
                }
                if payload.get("pulse") is not None:
                    record["pulse"] = self._number(
                        payload.get("pulse"), "pulse", 20, 250, integer=True
                    )
                note = self._text(payload.get("note", ""), "note", 200, required=False)
                if note:
                    record["note"] = note
                data["blood_pressure_records"].append(record)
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
            "name": 80, "bio": 120, "blood_type": 10, "allergies": 500,
            "emergency_contact": 120, "medical_conditions": 1000,
        }
        updates = {}
        for key, value in payload.items():
            if key in limits:
                updates[key] = self._number(value, key, *limits[key])
            elif key == "age":
                updates[key] = None if value is None else self._number(
                    value, key, 5, 120, integer=True)
            elif key == "hobbies":
                if not isinstance(value, list):
                    raise ValueError("hobbies must be a list of text values")
                hobbies, seen = [], set()
                for entry in value:
                    hobby = self._text(entry, "hobby", 30)
                    if hobby.casefold() not in seen:
                        seen.add(hobby.casefold())
                        hobbies.append(hobby)
                if len(hobbies) > 10:
                    raise ValueError("hobbies must have at most 10 entries")
                updates[key] = hobbies
            elif key == "avatar_color":
                color = self._text(value, key, 20)
                if color not in ("blue", "green", "purple", "orange", "pink"):
                    raise ValueError(
                        "avatar_color must be one of blue, green, purple, orange, pink")
                updates[key] = color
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

    # --- Local login account (single user, stored in the same JSON file) ---

    @staticmethod
    def _public_account(account):
        if isinstance(account, dict) and account.get("username"):
            return {"has_account": True, "username": account["username"]}
        return {"has_account": False, "username": ""}

    @staticmethod
    def _hash_password(password, salt):
        return hashlib.pbkdf2_hmac(
            "sha256", password.encode("utf-8"), salt, 210000, dklen=32
        ).hex()

    @staticmethod
    def _validate_username(value):
        username = HealthData._text(value, "username", 40)
        if len(username) < 3:
            raise ValueError("Username must be at least 3 characters")
        return username

    @staticmethod
    def _validate_password(value):
        if not isinstance(value, str):
            raise ValueError("password must be text")
        if len(value) < 6:
            raise ValueError("Password must be at least 6 characters")
        if len(value) > 128:
            raise ValueError("Password must be at most 128 characters")
        return value

    def _check_password(self, account, password):
        if not isinstance(password, str) or not password:
            return False
        try:
            salt = bytes.fromhex(account["salt"])
        except (TypeError, ValueError):
            return False
        candidate = self._hash_password(password, salt)
        return hmac.compare_digest(candidate, account["password_hash"])

    def auth_status(self):
        with self._lock:
            return self._public_account(self._dashboard.get("account"))

    def register_account(self, payload):
        if not isinstance(payload, dict):
            raise ValueError("Request body must be an object")
        username = self._validate_username(payload.get("username"))
        password = self._validate_password(payload.get("password"))
        with self._lock:
            if self._dashboard.get("account"):
                raise ValueError("A login account already exists on this device")
            salt = secrets.token_bytes(16)
            self._dashboard["account"] = {
                "username": username,
                "salt": salt.hex(),
                "password_hash": self._hash_password(password, salt),
                "created_at": datetime.now().astimezone().isoformat(),
            }
            self._save()
            return {"ok": True, **self._public_account(self._dashboard["account"])}

    def login_account(self, payload):
        if not isinstance(payload, dict):
            raise ValueError("Request body must be an object")
        username = payload.get("username")
        password = payload.get("password")
        with self._lock:
            account = self._dashboard.get("account")
            if not account:
                raise ValueError("No login account exists yet — create one first")
            username_ok = (
                isinstance(username, str)
                and username.strip().casefold() == account["username"].casefold()
            )
            if not username_ok or not self._check_password(account, password):
                raise ValueError("Invalid username or password")
            return {"ok": True, **self._public_account(account)}

    def update_account(self, payload):
        """Change username and/or password; requires the current password."""
        if not isinstance(payload, dict):
            raise ValueError("Request body must be an object")
        with self._lock:
            account = self._dashboard.get("account")
            if not account:
                raise ValueError("No login account exists yet — create one first")
            if not self._check_password(account, payload.get("current_password")):
                raise ValueError("Current password is incorrect")
            new_username = account["username"]
            if payload.get("username") is not None:
                new_username = self._validate_username(payload.get("username"))
            new_password = payload.get("new_password")
            if new_password:
                self._validate_password(new_password)
                salt = secrets.token_bytes(16)
                account["salt"] = salt.hex()
                account["password_hash"] = self._hash_password(new_password, salt)
            account["username"] = new_username
            self._save()
            return {"ok": True, **self._public_account(account)}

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
            blood_pressure = sorted(
                (item for item in data.get("blood_pressure_records", [])
                 if start <= item.get("date", "") <= end),
                key=lambda item: item["date"],
            )
            systolic_by_day = {}
            diastolic_by_day = {}
            for item in blood_pressure:
                systolic_by_day[item["date"]] = item["systolic"]
                diastolic_by_day[item["date"]] = item["diastolic"]
            latest_bp = blood_pressure[-1] if blood_pressure else None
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
                "blood_pressure_readings": len(blood_pressure),
                "blood_pressure_average_systolic": (
                    round(sum(item["systolic"] for item in blood_pressure) / len(blood_pressure))
                    if blood_pressure else None
                ),
                "blood_pressure_average_diastolic": (
                    round(sum(item["diastolic"] for item in blood_pressure) / len(blood_pressure))
                    if blood_pressure else None
                ),
                "blood_pressure_latest": (
                    {
                        "date": latest_bp["date"],
                        "systolic": latest_bp["systolic"],
                        "diastolic": latest_bp["diastolic"],
                        "category": self.blood_pressure_category(
                            latest_bp["systolic"], latest_bp["diastolic"]
                        ),
                    } if latest_bp else None
                ),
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
                    "systolic": systolic_by_day,
                    "diastolic": diastolic_by_day,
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
                ("blood_pressure", "blood_pressure_records"),
                ("steps", "steps.week"),
                ("steps", "hourly_steps"),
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
        if kind == "blood_pressure":
            summary = "Blood pressure: %s/%s mmHg · %s" % (
                record.get("systolic", ""), record.get("diastolic", ""),
                HealthData.blood_pressure_category(
                    record.get("systolic", 0), record.get("diastolic", 0)
                ) if record.get("systolic") else record.get("category", ""),
            )
            if record.get("pulse"):
                summary += " · Pulse %s bpm" % record["pulse"]
            if record.get("note"):
                summary += " · %s" % record["note"]
            return summary
        if kind == "steps":
            if "hour" in record:
                return "Steps (%s): %s" % (
                    HealthData._hour_label(record["hour"]), record.get("count", 0)
                )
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
                # Backups never carry the password hash/salt; restoring one
                # asks the user to create a fresh login on the new device.
                "data": {**deepcopy(self._dashboard),
                         "account": self._public_account(self._dashboard.get("account"))},
            }

    @staticmethod
    def _empty_data():
        data = _default_data()
        data["user"]["name"] = "USER"
        data["profile"].update({
            "height_cm": None,
            "weight_kg": None,
            "age": None,
            "hobbies": [],
            "bio": "",
            "avatar_color": "blue",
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
        data["hourly_steps"] = []
        data["nutrition"] = []
        data["weight_records"] = []
        data["exercise_records"] = []
        data["sleep_records"] = []
        data["mood_records"] = []
        data["blood_pressure_records"] = []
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

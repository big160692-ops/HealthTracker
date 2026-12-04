"""Sample health data and in-memory dashboard operations."""

from copy import deepcopy
from threading import RLock


class HealthData:
    """Owns the sample dashboard state and its small set of mutations."""

    def __init__(self):
        self._lock = RLock()
        self._dashboard = {
            "user": {"greeting": "Good Morning", "name": "USER"},
            "sleep": {
                "labels": ["Nov 1", "Nov 2", "Nov 3", "Nov 4", "Nov 5"],
                "awake_hours": [12, 9, 7, 10, 4],
                "sleep_hours": [8, 8, 9, 7, 12],
            },
            "heart_rate": {"bpm": 121},
            "calories": {"burned": 600, "goal": 1200},
            "steps": {
                "goal": 10000,
                "week": [
                    {"day": "Mon", "count": 6500},
                    {"day": "Tue", "count": 4800},
                    {"day": "Wed", "count": 9800},
                    {"day": "Thu", "count": 5900},
                    {"day": "Fri", "count": 7600},
                    {"day": "Sat", "count": 3900},
                    {"day": "Sun", "count": 6500},
                ],
            },
            "tasks": [
                {"id": "morning-walk", "label": "10,000 Steps", "weight": 24, "done": True},
                {"id": "drink-water", "label": "Drink 2L Water", "weight": 22, "done": True},
                {"id": "take-vitamins", "label": "Take Your Vitamins", "weight": 18, "done": True},
                {"id": "stretch", "label": "Stretch for 10 Minutes", "weight": 18, "done": False},
                {"id": "evening-walk", "label": "Eat a Balanced Meal", "weight": 18, "done": False},
            ],
            "hydration": {"intake_ml": 1600, "goal_ml": 2000},
            "nutrition": [
                {"meal": "Breakfast", "description": "Oats, berries & yogurt", "calories": 380},
                {"meal": "Lunch", "description": "Grilled chicken & greens", "calories": 520},
                {"meal": "Dinner", "description": "Salmon, brown rice & greens", "calories": 610},
            ],
        }

    def dashboard(self):
        """Return a detached snapshot so callers cannot mutate internal state."""
        with self._lock:
            result = deepcopy(self._dashboard)
            tasks = result["tasks"]
            total_weight = sum(task.get("weight", 1) for task in tasks)
            result["task_completion"] = round(
                sum(task.get("weight", 1) for task in tasks if task["done"])
                * 100
                / total_weight
            ) if total_weight else 0
            result["steps"]["today"] = result["steps"]["week"][-1]["count"]
            return result

    def toggle_task(self, task_id):
        with self._lock:
            for task in self._dashboard["tasks"]:
                if task["id"] == task_id:
                    task["done"] = not task["done"]
                    return self.dashboard()
        return None

    def add_water(self, amount_ml):
        if isinstance(amount_ml, bool) or not isinstance(amount_ml, int):
            raise ValueError("amount_ml must be a whole number")
        if amount_ml < 1 or amount_ml > 2000:
            raise ValueError("amount_ml must be between 1 and 2000")
        with self._lock:
            self._dashboard["hydration"]["intake_ml"] += amount_ml
            return self.dashboard()

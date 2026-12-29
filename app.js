// Swap this later for the Stick's file or endpoint, e.g. "/workouts.json".
const DATA_URL = "workouts.json";

const statusEl = document.getElementById("status");
const listEl = document.getElementById("workouts");

function showStatus(message) {
  statusEl.hidden = false;
  statusEl.textContent = message;
  listEl.hidden = true;
  listEl.replaceChildren();
}

function formatDate(isoDate) {
  const match = /^(\d{4})-(\d{2})-(\d{2})$/.exec(isoDate || "");
  if (!match) return isoDate || "Unknown date";
  const date = new Date(Number(match[1]), Number(match[2]) - 1, Number(match[3]));
  return date.toLocaleDateString(undefined, {
    weekday: "short",
    month: "short",
    day: "numeric",
    year: "numeric",
  });
}

function formatExercise(exercise) {
  const name = exercise && exercise.name ? String(exercise.name) : "Exercise";
  const sets = Array.isArray(exercise && exercise.sets) ? exercise.sets : [];
  const reps = sets.map((set) => (set && set.reps != null ? set.reps : "?"));
  const count = reps.length;
  const setWord = count === 1 ? "set" : "sets";
  const titled = name.charAt(0).toUpperCase() + name.slice(1);
  return titled + " - " + count + " " + setWord + ": " + reps.join(", ");
}

function sortNewestFirst(workouts) {
  return workouts.slice().sort((a, b) => {
    const aKey = (a && (a.startedAt || a.date)) || "";
    const bKey = (b && (b.startedAt || b.date)) || "";
    return String(bKey).localeCompare(String(aKey));
  });
}

function renderWorkouts(workouts) {
  listEl.replaceChildren();
  for (const workout of workouts) {
    const item = document.createElement("li");
    item.className = "workout";

    const heading = document.createElement("h2");
    heading.textContent = formatDate(workout && workout.date);
    item.appendChild(heading);

    const exercises = document.createElement("ul");
    const list = Array.isArray(workout && workout.exercises) ? workout.exercises : [];
    for (const exercise of list) {
      const line = document.createElement("li");
      line.textContent = formatExercise(exercise);
      exercises.appendChild(line);
    }
    item.appendChild(exercises);
    listEl.appendChild(item);
  }

  statusEl.hidden = true;
  listEl.hidden = false;
}

async function loadWorkouts() {
  try {
    const response = await fetch(DATA_URL);
    if (!response.ok) {
      throw new Error("Request failed");
    }
    const data = await response.json();
    const workouts = Array.isArray(data && data.workouts) ? data.workouts : [];
    if (workouts.length === 0) {
      showStatus("No workouts yet.");
      return;
    }
    renderWorkouts(sortNewestFirst(workouts));
  } catch (error) {
    showStatus("Could not load workouts. Check that the data file is available and try again.");
  }
}

loadWorkouts();

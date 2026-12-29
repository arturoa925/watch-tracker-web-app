# Workout history

A tiny static page for browsing workout history on a phone. It is plain HTML, CSS, and vanilla JavaScript: no build step and no packages. The same files can later be served from GitHub Pages or from an M5StickS3 on home Wi-Fi.

Sample data lives in `workouts.json`. The page loads that file with `fetch`. To point at the Stick later, change the `DATA_URL` constant at the top of `app.js`.

## Run locally

`fetch` needs HTTP, so open the folder with a static server rather than as a `file://` page:

```bash
python3 -m http.server 8000 --bind 127.0.0.1
```

Then visit `http://127.0.0.1:8000`.

## JSON schema

Firmware should write one JSON object. Keep it lean: the Stick only needs to record what the page displays, plus a few fields that make the log useful later.

```json
{
  "schemaVersion": 1,
  "workouts": [
    {
      "id": "wk_20261227_1745",
      "date": "2026-12-27",
      "startedAt": "2026-12-27T17:45:00-05:00",
      "endedAt": "2026-12-27T18:41:00-05:00",
      "exercises": [
        {
          "name": "flat bench press",
          "sets": [
            { "reps": 10 },
            { "reps": 8, "at": "2026-12-27T17:56:41-05:00" }
          ]
        }
      ]
    }
  ]
}
```

| Field | Type | Notes |
| --- | --- | --- |
| `schemaVersion` | number | Integer. Current version is `1`. Bump this if the shape changes. |
| `workouts` | array | Workout objects. File order does not matter; the page sorts newest first. |
| `workouts[].id` | string | Stable unique id for the session. |
| `workouts[].date` | string | Calendar date as `YYYY-MM-DD`. Used for the heading. |
| `workouts[].startedAt` | string | Session start, ISO 8601. Used for newest-first sorting. |
| `workouts[].endedAt` | string | Session end, ISO 8601. |
| `workouts[].exercises` | array | Exercises in the order they were performed. |
| `exercises[].name` | string | Exercise name as saved on the Stick. |
| `exercises[].sets` | array | One object per set. |
| `sets[].reps` | number | Rep count for that set. |
| `sets[].at` | string | Optional. ISO 8601 timestamp for the set. Omit it to keep the file small. |

The page lists each workout as its date, then one line per exercise in this form:

`Flat bench press - 3 sets: 10, 8, 8`

# Independent advisory cache prewarming

This infrastructure-only change can be reviewed and deployed independently
of the monorepo migration. It neither imports libraries nor changes any
candidate quality or vulnerability gates.

The main-branch workflow refreshes a missing or over-12-hour-old advisory
database at six-hour intervals, on changes to the advisory acquisition
infrastructure on main, and can be dispatched manually on main.
The reusable workflow validates database integrity, nonempty NVD, OSV,
GAD and REDHAT feeds, affected-version ranges and age before saving a
complete cache. The candidate scan retains its 24-hour limit. PRs run
offline regression tests and never run the main prewarmer or receive its
optional secret.

The optional repository Actions secret NVD_API_KEY enables direct NVD API
2.0 on the first attempt, with a mirror fallback. Without that secret,
both attempts use the mirror. No key is required to deploy the workflow.
Each attempt is bounded to 50 minutes; runner shutdown remains an
external failure. A canceled or unsuccessful acquisition cannot publish
a verified database. Partial feed cache transfer across runners is not
enabled: complete source acquisition and validation must succeed.

After review and merge, the main-branch push starts Warm verified advisory
database automatically.
Confirm the run succeeds and that the cache key and source counts are
reported. Later migration CI runs can restore that main-branch cache.

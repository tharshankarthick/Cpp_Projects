# Architecture
UI (src/ui) -> core (src/core) and database (src/database) -> files and SQLite.
Slow file work runs on a worker thread; database access stays on the UI thread.

## Tables
- cases 1-to-many evidence and audit_logs
- evidence 1-to-many analysis_results (deleted with its evidence)

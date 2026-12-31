# Development log

## 2026-12-30: Item 1 specification alignment and H1 validation

### Changes

- Added hart-count and scheduler configuration.
- Used `scheduler` for the Scala field and Emit parameter.
- Preserved the original model directories and variant labels
  for HARTS=1, SCHED=fixed.
- Exported HARTS and SCHED to the required test targets.
- Added the T4.topMt helper and configuration logging.
- Added a CSV checker without variant-label normalization.
- Formatted CPU.scala and Hazard.scala without changing logic.

### Verification

- Scala format checks and test compilation passed.
- The H1 regression passed all 44 tests across 10 suites.
- WaitStates W004 warnings remain recorded in the regression log.
- The revised CSV checker passed seven positive and negative cases.
- The normal make bench target completed all six configurations.
- Baseline-t4 (f4e54e7) and the candidate used the same eight ELFs.
- ELF SHA-256 checks passed before and after the measurements.
- All 60 workload rows matched exactly without label normalization.

### Evidence

Current results are stored in results/h1-aligned/:

- t4-baseline.csv
- t4-h1.csv
- elf-sha256.txt
- regression.log.gz (gzip archive of the unchanged raw log)
- comparison.log

Earlier measurements are retained in results/h1-initial/.
Those measurements used the initial H1 labels.

### Status

The candidate is an uncommitted working tree.
Commit and pull request review are pending.
Final-software validation under task #1b remains pending.
Multi-hart functional validation remains pending.

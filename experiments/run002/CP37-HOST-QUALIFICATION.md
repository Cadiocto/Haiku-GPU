# CP37-B host qualification

**Source commit:** pending final publication  
**Command:** bash experiments/run002/run-host-tests.sh  
**Runner:** existing .github/workflows/n150.yml, ubuntu-24.04, serial concurrency group n150-build  
**Status:** PENDING — no CP37-B workflow has started yet

The local execution environment has no materialized repository worktree. The GitHub Git Data API was used to prepare the reviewed source/test tree. This file intentionally records no test counts or PASS result before the remote job has actually run.

After the push-triggered workflow completes, record:
- exact Actions run ID / run number / head SHA;
- host test exit code and full output path;
- number of C++ test executables and Python scripts executed, plus pass/fail/skip counts;
- CP35 replay result and log;
- native build result and native output verification;
- artifact name, artifact ID, size and SHA-256;
- any warnings or unresolved errors.

No second build may overlap the first. A follow-up documentation-only result commit must use [skip ci] and be made only after the run has fully completed.

Physical laptop / Live / QEMU / install: NOT RUN.

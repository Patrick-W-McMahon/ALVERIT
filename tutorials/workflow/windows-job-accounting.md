# Interpret Windows Job Object accounting correctly

**Applies to:** Windows developer-tool and test-process supervision. This is a verification pattern, not a general process-termination utility.

## The misleading counter

A Windows Job Object has three useful accounting fields, but their names do not imply an accounting identity.

| Field | Meaning for a supervisor |
|---|---|
| `TotalProcesses` | Lifetime association count; not proof that every associated process ran successfully. |
| `ActiveProcesses` | Processes currently associated with the job; compare with a complete membership observation. |
| `TotalTerminatedProcesses` | Count of processes terminated due to a job limit violation, not all processes that exited. |

Do not assert `TotalProcesses - TotalTerminatedProcesses == ActiveProcesses`. An ordinary process exit can leave `TotalProcesses = 1`, `ActiveProcesses = 0`, and `TotalTerminatedProcesses = 0`. The incorrect equality rejects this settled state and can make a successful test appear to time out.

The field definitions come from Microsoft's [Job Object accounting structure](https://learn.microsoft.com/en-us/windows/win32/api/winnt/ns-winnt-jobobject_basic_accounting_information).

## A reusable evidence pattern

1. Create and retain an authorized private job for the run, with explicitly reviewed ownership and lifecycle settings. Keep the job exclusive to this run, with no later assignments after admission closes; unexpected nesting, breakaway, or other ownership uncertainty is a HOLD. Retain the actual process handle from launch; record process identity, creation time, scope, and original deadlines. Do not reopen or terminate a process based only on a numeric PID.
2. Obtain a complete process-ID list, then the accounting information, then another complete process-ID list using the **same retained job**. Check API success, buffer lengths/counts, unique process IDs, and agreement between both membership observations and the active count. A truncated or changing list is incomplete, never empty by inference.
3. For normal completion, wait for the retained process handle to become signaled, then require successful `GetExitCodeProcess` and record the exit code. Do not infer continued execution solely from `STILL_ACTIVE` (259), which can also be an actual exit code. Require repeated complete observations of the expected membership (zero for a job owned solely by this run). Keep the lifetime and limit-termination counters as diagnostic evidence; where the run is deliberately restricted to one associated process, require its expected lifetime count separately.
4. For an expired command, do not extend the original deadline or automatically launch another process. If the authorized private job has an independently reviewed termination path, use only that exact job within its preplanned cleanup allowance. Record the termination result, retained process exit, complete membership/accounting settlement, and handle closure. Otherwise HOLD for authorized resolution.
5. Require durable, fresh evidence and known ownership/settlement before releasing the run slot. The two membership queries bracket accounting but are not an atomic snapshot; repeat when stable, and verify current state before another admitted launch.

Illustrative, non-runnable acceptance predicate:

```text
complete = successful_and_complete(first, accounting, second)
          AND first.members == second.members
          AND accounting.active == size(first.members)

settled = owned_run AND retained_exit_observed
          AND complete AND first.members == expected_members
          AND repeated_consistent_observations
          AND original_deadline_respected
```

Check raw structure sizes and count plausibility as well. No predicate should turn an incomplete API response into success. Do not treat a limit-induced termination count as proof of a direct exit, an empty job, or successful test results.

## Observed lesson and scope

One benign synthetic control printed its expected output and exited normally with status zero within the allotted command time. Repeated successful membership queries returned an empty list, with active count zero and lifetime count one. The limit-termination count remained zero. A supervisor insisting on the incorrect equality above reported HOLD until its deadline; that was an accounting interpretation error, not evidence the fixture was still running.

A subsequent, separately reviewed synthetic qualification corrected that interpretation. Three isolated controls produced their intended exit codes: normal completion `0`, deliberate failure `7`, and explicit private-job timeout termination `125`. Each finished with `ActiveProcesses = 0`, `TotalProcesses = 1`, and `TotalTerminatedProcesses = 0`. All 26 recorded bracket observations were checked, including complete final empty membership observations, retained exit identity, handle closure and the original deadlines. The explicit termination result is independent of the limit-violation counter.

This is scoped synthetic verification on Windows, not proof of a nested supervisor, compiler/build workflow, product test, or arbitrary descendant handling. Other environments require their own evidence. Do not change security protections, kill unrelated processes, or repeat a run whose owned process state is unresolved.

## Official references

- [Job Objects overview](https://learn.microsoft.com/en-us/windows/win32/procthread/job-objects)
- [QueryInformationJobObject](https://learn.microsoft.com/en-us/windows/win32/api/jobapi2/nf-jobapi2-queryinformationjobobject)
- [Job process-ID list structure](https://learn.microsoft.com/en-us/windows/win32/api/winnt/ns-winnt-jobobject_basic_process_id_list)
- [GetExitCodeProcess](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-getexitcodeprocess)
- [TerminateJobObject](https://learn.microsoft.com/en-us/windows/win32/api/jobapi2/nf-jobapi2-terminatejobobject)

## Verify a decision model before touching the native adapter

The companion [synthetic completion-policy fixture](completion-policy-fixture.cpp) and [invariant probe](completion-policy-invariant-probe.cpp) isolate a lesson from ProofRunKit development: distinguish root exit, known exit code, owned-resource settlement, deadline evidence, and the final outcome. A settled resource receipt can coexist with a failed or unknown operation; it does not confer permission to retry. A nonzero root exit can be verified without being a passing test. Unobserved evidence and contradictory observations must remain HOLD rather than being filled in from assumptions.

Both files are standalone educational C++17. The probe includes the unchanged model and enumerates every combination of its defined finite observation enums, a deadline flag and two illustrative diagnostic codes (0 and 7). It checks independent outcome invariants and the number of verified-root outcomes; the other category counts are observations, not a complete independently authored truth table. Neither example launches or controls a process, calls Windows APIs, reads ownership data, changes deadlines, or determines whether a real adapter may run.

```sh
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O0 -g completion-policy-fixture.cpp -o policy-debug
./policy-debug
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O3 -DNDEBUG completion-policy-fixture.cpp -o policy-release
./policy-release
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O0 completion-policy-invariant-probe.cpp -o probe-debug
./probe-debug
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O3 -DNDEBUG completion-policy-invariant-probe.cpp -o probe-release
./probe-release
```

Actual direct Linux x86-64 GCC 14.2 runs in both configurations passed 40 named model checks and 230,400 synthetic observations; 2 verified-root, 20 refused-start, 14 deadline-settled, 230,346 HOLD and 18 pending outcomes were observed in each probe. Independent review and reruns reproduced these results. This is a model-level test, not a Windows production-adapter qualification, real process result, proof of correct OS observations, or permission to change a safety gate. The actual process collector, lifecycle and cleanup contract need their own native tests.

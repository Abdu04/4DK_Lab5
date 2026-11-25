# COE 4DK4 Lab 5 — Cross-Layer Network Protocol Design and Simulation

Discrete-event simulation of two ARQ sender–receiver links that share one
forward data channel. Each sender must win a reservation on a separate
slotted-ALOHA reservation channel (adapted from Lab 3 Part 6) before it can
send a data frame. The ARQ is the general Selective-Repeat protocol of Lab 4
with send window `Ws` and receive window `Wr`: `Wr = 1` gives GBN and
`Ws = Wr = 1` gives S&W. Everything is written on the same `simlib` library
as the earlier labs.

## Running

```bash
make                      # builds ./arq_mac_sim
./arq_mac_sim             # all experiments (about 3 minutes)
./arq_mac_sim 5           # only one part (1, 2, 5 or 6)
python3 plot_results.py   # needs matplotlib
```

Everything is written to `results/`: `part1_trace.txt` (event traces), one
CSV per experiment (one line per curve, MAC case, data point and seed), one
`*_summary.csv` per experiment (mean and 95% confidence interval over the
seeds for every data point) and one PNG per plot.

## Files

| File | Contents |
| --- | --- |
| `simparameters.h` | Link and MAC parameters, run lengths, seeds, and every experiment's parameter values |
| `main.c/h` | Data structures, one simulation run (`simulation_run_arq_mac`), `main` |
| `mac.c/h` | Reservation MAC: minislot events, requests, collisions and backoff, data slot assignment, data slot start event |
| `channel.c/h` | Reservation channel state (IDLE / SUCCESS / COLLISION), unchanged from Lab 3 |
| `sender.c/h` | ARQ sender of each link (from Lab 4): frame selection in a data slot, end of transmission, timeout and ACK arrival events |
| `receiver.c/h` | ARQ receiver of each link (from Lab 4): data frame arrival, errors, receive window, ACK generation |
| `experiments.c/h` | The three MAC cases and the parameter sweeps for Parts 1, 2, 5 and 6 |
| `output.c/h` | Event trace and CSV output |
| `cleanup.c/h` | Frees a run's memory |
| `simlib.c/h`, `trace.h` | Unchanged from Labs 3 and 4 |
| `plot_results.py` | Draws the plots and writes the summary files |

## Model and assumptions (for the report)

**Links and timing.** Lab 4 parameters: 1000-bit frames at 1 Mbps, so the
data frame transmission time is `D = 1 ms`; propagation delay 5 ms each way
(10 ms round trip); default timeout 15 ms. All frames have the same length.
Each receiver has its own dedicated reverse channel, so ACKs are sent without
contention. ACK transmission time and processing times are neglected. ACK
errors are included (probability `pa`), as are data frame errors (`pd`),
drawn as in Lab 4.

**MAC cycle.** One cycle is one frame time `D`. The reservation channel has
`M` minislots per cycle, each `D / M` long, numbered 0, 1, 2, ... from
`t = 0`. The data channel carries one frame per data slot of length `D`.
Three MAC cases are simulated for every data point:

| Case | Minislots per frame time | Access rule |
| --- | --- | --- |
| `Sched M=10` | 10 (Lab 3 Part 6 default, 0.1 ms) | Scheduled baseline: link 0 uses the even-numbered minislots, link 1 the odd-numbered ones. No collisions. |
| `Sched M=2` | 2 (0.5 ms) | Same scheduled rule, so each sender has one minislot per cycle. No collisions. |
| `ALOHA M=2` | 2 (0.5 ms) | Slotted-ALOHA contention: either sender may use either minislot. |

`Sched M=10` against `Sched M=2` isolates the effect of fewer reservation
(transmission) opportunities per cycle. `Sched M=2` against `ALOHA M=2`
isolates the effect of contention, since the minislots are the same.

**Reservation policy.**
- One reservation per frame. A sender holds at most one reservation at a
  time and can only start its next request once its current data slot is
  over (as in Lab 3 Part 6, where a station reserved its next packet after
  the previous one finished).
- A sender that holds no reservation and has an eligible frame sends its
  first request in the next minislot it may use. The result is known at the
  end of the minislot (reservation-channel feedback delay neglected).
- Retry rule (contention case): after its `Nc`-th collision a sender waits
  a number of minislots drawn uniformly from `[0, 2^Nc)`, `Nc` capped at 10,
  then requests again: the Lab 3 binary exponential backoff counted in
  minislots. Two backlogged senders therefore do not keep colliding in the
  same minislot, and the system always makes progress.
- A successful request gets the earliest data slot that starts at or after
  the end of its minislot and after every slot already assigned (FCFS, as in
  Lab 3 Part 6). Data slots start on minislot boundaries.
- A reservation is valid for that one data slot only. If ARQ has no eligible
  frame when the slot starts, the slot stays idle and the reservation
  expires. If ARQ has no eligible frame left when a request is due, the
  request is withdrawn.

**ARQ and MAC interaction.**
- ARQ decides which frame is eligible, the MAC decides when the link can
  send. The frame is chosen when the data slot starts: frames that have
  timed out go first (lowest sequence number first), otherwise a new frame
  if `next_seq < send_base + Ws` and the source has frames. Retransmissions
  compete with new frames only inside their own link (they take the link's
  next slot ahead of new frames). They get no priority over the other link
  and need a reservation like any other frame.
- Each frame has its own timer (Lab 4). It starts when the frame's last bit
  leaves the sender and restarts at the end of every retransmission. A
  timer therefore never runs while its frame is waiting for channel access,
  and the time from timer start to the ACK is always the fixed 10 ms
  propagation round trip. MAC waiting never causes a premature timeout.
- A timeout can occur while the link is waiting for channel access for
  another frame (or holds a data slot that has not started). The timed-out
  frame is marked and is sent in that next data slot, ahead of the new frame.
  The timeout rule is as in Lab 4: frames from `i + Wr` up are also resent,
  so `Wr = 1` is go-back-N.
- If an ACK arrives for a frame that is waiting for channel access to be
  retransmitted, the retransmission is cancelled and the slot carries the
  next eligible frame instead.
- The MAC access delay of a reservation is the time from when the sender
  starts waiting for channel access (it holds no reservation and has an
  eligible frame) to the start of its data slot. It is reported separately
  from the fixed propagation delay.
- Events at the same instant run in the order in which they were scheduled.
  All event times are multiples of the minislot length and are snapped to
  that grid, so ACK arrivals, timeouts, ends of transmission and data slot
  starts at a minislot boundary run before the minislot boundary event. A
  sender that becomes ready at a boundary can request in the minislot that
  starts there. A timeout at the same instant as an ACK arrival runs first
  (as in Lab 4).

**Performance measures.** `T` is the clock time at the end of the run.
- Normalized throughput of link `i` = distinct frames delivered in order on
  link `i` × `D` / `T`.
- Shared-channel efficiency = sum of the two link throughputs.
- Attempts per frame = data transmissions / distinct frames delivered (both
  links).
- Mean MAC access delay, collisions per reservation and the fraction of
  reserved slots left unused.
- Finite transfers: each link has `N` frames at `t = 0`. A link's completion
  time runs from `t = 0`, when both senders start reserving (so the initial
  channel-access waiting, including the certain collision in minislot 0 of
  `ALOHA M=2`, is included), to the arrival of the ACK that acknowledges the
  link's last outstanding frame. The run ends when both links have completed,
  and that time is `T`.

**Experiments** (part numbers of Section 2 of Lab 4). GBN uses `Wr = 1`, SR
uses `Wr = Ws` (`Ws = 1` is S&W for both). Every data point is run for GBN
and SR with all three MAC cases.

| Part | Varied | Held fixed | Run length |
| --- | --- | --- | --- |
| 1. Verification traces | pd = pa = 0, then pd = pa = 0.3 | 10 frames per link, Ws = 8, Tout = 15 ms, seed 400435085 | One transfer each |
| 2. Backlogged, no errors | Ws = 1 to 20 | pd = pa = 0, Tout = 15 ms | 200000 delivered frames per seed |
| 5. Timeout | Tout = 2 to 100 ms | Ws = 6, pd = pa = 0.1 | 200000 delivered frames per seed |
| 6. Finite transfer | Ws = 1 to 40; (pd, pa) = (0, 0), (0.05, 0), (0.05, 0.05) | N = 100 frames per link, Tout = 15 ms | 200 transfers per seed |

Seeds: 400435085 (a group member's student number), 333333, 222222 and
44444, the same for every protocol and MAC case. Plot markers are the mean
over the seeds and error bars are the 95% confidence interval of the mean
(Student t with 3 degrees of freedom). Scheduled runs without errors are
deterministic, so all seeds give the same result.

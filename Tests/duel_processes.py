"""Local Development-build probe. Launch actual UE processes or validate saved logs."""
import argparse
import re
import subprocess
import time
from pathlib import Path


def check(condition, reason):
    if not condition:
        raise RuntimeError(reason)


def read(path):
    if not path.exists():
        return ""
    data = path.read_bytes()
    return data.decode("utf-16" if data.startswith(b"\xff\xfe") else "utf-8", errors="replace")


def validate(folder, matches):
    match_ids = set()
    for index in range(matches):
        server = read(folder / f"server-{index}.log")
        ids = re.findall(r"NoiseArena ready match=(\w+)", server)
        check(len(ids) == 1 and ids[0] not in match_ids, f"server {index}: missing or reused arena ID")
        match_ids.add(ids[0])
        emitted = re.findall(r"NoiseEmit match=(\w+) id=(\d+) station=(\d+)", server)
        check(len(emitted) >= 2 and all(row[0] == ids[0] for row in emitted), "invalid event origin")
        check(len(set(emitted)) == len(emitted), "duplicate server event")
        budgets = re.findall(r"NoiseBudget player=(\d+) received=400 allowed=(\d+)", server)
        check(len(budgets) == 2 and len({player for player, _ in budgets}) == 2, "expected two client probes")
        check(all(0 < int(count) < 400 for _, count in budgets), "input gate did not throttle")
        deliveries = []
        for slot in range(2):
            log = read(folder / f"client-{index}-{slot}.log")
            check("NoiseProbe sent=400" in log, "incomplete client probe")
            events = re.findall(r"NoisePlayback match=(\w+) id=(\d+) station=(\d+)", log)
            check(len(events) >= 2, f"client {index}/{slot}: fewer than two playback requests")
            check(events[0] in emitted, "client event from another match")
            start = emitted.index(events[0])
            check(events == emitted[start:start+len(events)], "missing, repeated or foreign event")
            check(start + len(events) >= len(emitted)-1, "client stopped receiving events")
            deliveries.append(set(events))
        check(len(deliveries[0] & deliveries[1]) >= 2, "insufficient shared events")
        print(f"Match {index}: {len(emitted)} emissions, client dispatches "
              f"{[len(events) for events in deliveries]}, per-pawn admissions {budgets}")


def launch(args):
    folder = args.logs.resolve()
    folder.mkdir(parents=True, exist_ok=False)
    processes = []

    def start(executable, name, options):
        command = [str(executable.resolve()), *options, "-unattended", "-nosplash",
                   "-forcelogflush", f"-abslog={folder / (name+'.log')}"]
        processes.append(subprocess.Popen(command, cwd=executable.resolve().parent))

    def alive():
        for process in processes:
            check(process.poll() is None, f"Unreal exited early, inspect {folder}")

    try:
        for index in range(args.matches):
            start(args.server, f"server-{index}", ["/Engine/Maps/Entry", "-MULTIHOME=127.0.0.1",
                                                   f"-port={args.port+index}"])
        deadline = time.monotonic()+120
        while not all("NoiseArena ready" in read(folder / f"server-{i}.log") for i in range(args.matches)):
            alive()
            check(time.monotonic()<deadline, "server startup timed out")
            time.sleep(.5)
        for index in range(args.matches):
            for slot in range(2):
                start(args.client, f"client-{index}-{slot}", [f"127.0.0.1:{args.port+index}",
                                                              "-NoiseProbe", "-nullrhi", "-nosound"])
        deadline = time.monotonic()+150
        while not all("NoiseProbe sent=400" in read(folder / f"client-{i}-{s}.log")
                      for i in range(args.matches) for s in range(2)):
            alive()
            check(time.monotonic()<deadline, "client probes timed out")
            time.sleep(.5)
        time.sleep(16)
        alive()
        validate(folder,args.matches)
    finally:
        for process in reversed(processes):
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=8)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--logs", required=True, type=Path)
    parser.add_argument("--matches", type=int, default=2, choices=range(1,9))
    parser.add_argument("--port", type=int, default=17777)
    parser.add_argument("--server", type=Path)
    parser.add_argument("--client", type=Path)
    parser.add_argument("--validate-only", action="store_true")
    options = parser.parse_args()
    if options.validate_only:
        validate(options.logs,options.matches)
    else:
        if not all(path and path.is_file() for path in (options.server, options.client)):
            parser.error("pass paths to both Development binaries")
        if not 1024 <= options.port <= 65536-options.matches:
            parser.error("invalid starting port")
        launch(options)

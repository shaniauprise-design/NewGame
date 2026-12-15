"""Synthetic logs exercise the checker only. No Unreal processes are launched here."""
from pathlib import Path
import tempfile
import contextlib
import io
from duel_processes import validate

with tempfile.TemporaryDirectory() as directory:
    folder = Path(directory)
    for i in range(2):
        events = "".join(f"NoiseEmit match=arena{i} id={n} station=0\n" for n in range(1,5))
        budget = "".join(f"NoiseBudget player={s} received=400 allowed=161\n" for s in range(2))
        (folder / f"server-{i}.log").write_text(f"NoiseArena ready match=arena{i}\n"+events+budget)
        for s in range(2):
            (folder / f"client-{i}-{s}.log").write_text("NoiseProbe sent=400\n"+events.replace("NoiseEmit","NoisePlayback"))
    with contextlib.redirect_stdout(io.StringIO()):
        validate(folder,2)
    client = folder / "client-1-0.log"
    good = client.read_text()
    for broken in (good.replace("arena1","arena0"), good.replace("id=2","id=1"),
                   good.replace("id=2","id=3"),good.replace("sent=400","sent=30")):
        client.write_text(broken)
        try:
            with contextlib.redirect_stdout(io.StringIO()):
                validate(folder,2)
        except RuntimeError:
            continue
        raise AssertionError("invalid client log accepted")
print("PASS synthetic log parser: isolated clients, wrong server, duplicate, gap, incomplete input")

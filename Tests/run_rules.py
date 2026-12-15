#!/usr/bin/env python3
import os
import shlex
import subprocess
import tempfile
import sys
from pathlib import Path

source = Path(__file__).resolve().with_name("rules.cpp")
with tempfile.TemporaryDirectory(prefix="noise-rules-") as directory:
    binary = Path(directory, "noise_rules")
    compiler = shlex.split(os.environ.get("CXX", "c++"))
    subprocess.run([*compiler, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                    str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
    subprocess.run([*compiler, "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror", "-pedantic",
                    str(source.with_name("load.cpp")), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)

subprocess.run([sys.executable, str(source.with_name("hotel_route.py"))], check=True)

subprocess.run([sys.executable, str(source.with_name("test_duel_logs.py"))], check=True)

subprocess.run([sys.executable, str(source.with_name("ue59.py"))], check=True)

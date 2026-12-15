#!/usr/bin/env python3
import os
import shlex
import subprocess
import tempfile
from pathlib import Path

source = Path(__file__).resolve().with_name("rules.cpp")
with tempfile.TemporaryDirectory(prefix="noise-rules-") as directory:
    binary = Path(directory, "noise_rules")
    compiler = shlex.split(os.environ.get("CXX", "c++"))
    subprocess.run([*compiler, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                    str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)

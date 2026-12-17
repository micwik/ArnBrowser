#!/usr/bin/env python3
"""Line coverage of ArnBrowser/src by the tests.

  tests/coverage.py <build folder> [--qmake <qmake>] [--jobs <n>] [--unrun] [--markdown]

Builds tests.pro with gcc coverage in the build folder (made if missing, not in the source tree),
runs ArnBrowserTestAll and prints the result for each source file. Needs gcc 9 or later with its
gcov, nothing else. The generated moc, ui and qrc code is not counted. src/main.cpp is not a part
of the tests and not counted either.
"""

import argparse
import collections
import glob
import gzip
import json
import os
import re
import subprocess
import sys

TESTS_DIR = os.path.dirname(os.path.realpath(__file__))
SRC_DIR   = os.path.realpath(os.path.join(TESTS_DIR, "..", "src"))


def build(build_dir, qmake, jobs):
    # The flags for release are replaced, otherwise its -O2 is used and gives wrong line counts
    subprocess.check_call([qmake, "-r", "QMAKE_CXXFLAGS_RELEASE=--coverage -O0",
                           "QMAKE_LFLAGS+=--coverage", os.path.join(TESTS_DIR, "tests.pro")],
                          cwd=build_dir, stdout=subprocess.DEVNULL)
    subprocess.check_call(["make", "-j%d" % jobs], cwd=build_dir, stdout=subprocess.DEVNULL)


def find_gcov(prog_dir):
    """The gcov of the same version as the used compiler"""
    with open(os.path.join(prog_dir, "Makefile")) as f:
        match = re.search(r"^CXX\s*=\s*(\S+)", f.read(), re.M)
    cxx = match.group(1) if match else "g++"
    return cxx.replace("g++", "gcov") if "g++" in cxx else "gcov"


def remove_files(prog_dir, pattern):
    for name in glob.glob(os.path.join(prog_dir, pattern)):
        os.remove(name)


def collect(prog_dir):
    """Returns the run counts: {file: {line: count}}, {file: {function: count}}"""
    remove_files(prog_dir, "*.gcov.json.gz")
    data_files = [os.path.basename(f) for f in glob.glob(os.path.join(prog_dir, "*.gcda"))]
    if not data_files:
        sys.exit("No coverage data in " + prog_dir)
    subprocess.check_call([find_gcov(prog_dir), "--json-format"] + sorted(data_files), cwd=prog_dir,
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    lines = collections.defaultdict(dict)
    funcs = collections.defaultdict(dict)
    for json_file in glob.glob(os.path.join(prog_dir, "*.gcov.json.gz")):
        with gzip.open(json_file) as f:
            data = json.loads(f.read().decode("utf-8"))
        for entry in data["files"]:
            path = os.path.realpath(os.path.join(data["current_working_directory"], entry["file"]))
            if not path.startswith(SRC_DIR + os.sep):
                continue
            name = os.path.relpath(path, SRC_DIR)
            for line in entry["lines"]:
                num = line["line_number"]
                lines[name][num] = max(lines[name].get(num, 0), line["count"])
            for func in entry["functions"]:  # Same start line is e.g. variants of a constructor
                pos = func["start_line"]
                funcs[name][pos] = max(funcs[name].get(pos, 0), func["execution_count"])
    return lines, funcs


def percent(part, total):
    return 100.0 * part / total if total else 100.0


def print_result(lines, funcs, is_markdown):
    if is_markdown:
        print("| File | Lines | Run | Line cov | Functions run | Func cov |")
        print("|---|---:|---:|---:|---:|---:|")
        fmt = "| %s | %d | %d | %.1f %% | %d / %d | %.1f %% |"
    else:
        print("%-22s %6s %6s %8s  %s" % ("File", "Lines", "Run", "Cov", "Functions"))
        fmt = "%-22s %6d %6d %6.1f %%  %d / %d  %.1f %%"
    total = [0, 0, 0, 0]
    for name in sorted(lines) + [None]:
        if name:
            val = [len(lines[name]), sum(1 for c in lines[name].values() if c),
                   sum(1 for c in funcs[name].values() if c), len(funcs[name])]
            total = [a + b for a, b in zip(total, val)]
            text = "`src/%s`" % name if is_markdown else name
        else:
            val = total
            text = "**Total**" if is_markdown else "TOTAL"
        print(fmt % (text, val[0], val[1], percent(val[1], val[0]),
                     val[2], val[3], percent(val[2], val[3])))


def print_unrun(lines):
    print("\nLines not run:")
    for name in sorted(lines):
        with open(os.path.join(SRC_DIR, name), encoding="utf-8") as f:
            text = f.read().split("\n")
        for num in sorted(lines[name]):
            if not lines[name][num]:
                print("%s:%d: %s" % (name, num, text[num - 1].strip()))


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("build_dir", help="build folder, outside the source tree")
    parser.add_argument("--qmake", default="qmake6", help="qmake for the Qt version to use (qmake6)")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 1, help="parallel compile jobs")
    parser.add_argument("--unrun", action="store_true", help="also list the lines not run")
    parser.add_argument("--markdown", action="store_true", help="print as a Markdown table")
    args = parser.parse_args()

    build_dir = os.path.realpath(args.build_dir)
    if (build_dir + os.sep).startswith(TESTS_DIR + os.sep):
        sys.exit("Use a build folder outside " + TESTS_DIR)
    os.makedirs(build_dir, exist_ok=True)
    build(build_dir, args.qmake, args.jobs)

    prog_dir = os.path.join(build_dir, "ArnBrowserTestAll")
    remove_files(prog_dir, "*.gcda")
    status = subprocess.call([os.path.join(prog_dir, "ArnBrowserTestAll"), "-silent"], cwd=prog_dir,
                             stdout=sys.stderr)
    lines, funcs = collect(prog_dir)
    print_result(lines, funcs, args.markdown)
    if args.unrun:
        print_unrun(lines)
    if status:
        sys.exit("ArnBrowserTestAll failed, exit code %d" % status)


if __name__ == "__main__":
    main()

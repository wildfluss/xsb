"""Require both process success and an exact completion line under run_xsb's watchdog."""
import argparse
from pathlib import Path
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--expect", required=True)
    parser.add_argument("--forbid", action="append", default=[],
                        help="reject this text anywhere in process output")
    parser.add_argument("--timeout", type=float, default=180)
    parser.add_argument("command", nargs=argparse.REMAINDER)
    args = parser.parse_args()
    command = args.command[1:] if args.command[:1] == ["--"] else args.command
    if not command:
        parser.error("provide a test command")
    result = subprocess.run([sys.executable, str(Path(__file__).with_name("run_xsb.py")),
                             "--timeout", str(args.timeout), "--", *command],
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    sys.stdout.buffer.write(result.stdout)
    if result.returncode:
        return result.returncode
    if args.expect.encode() not in result.stdout.splitlines():
        print("Missing exact completion line: " + args.expect, file=sys.stderr)
        return 1
    for forbidden in args.forbid:
        if forbidden.encode() in result.stdout:
            print("Forbidden output: " + forbidden, file=sys.stderr)
            return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

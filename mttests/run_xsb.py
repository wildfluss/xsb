"""Run a test process with a watchdog that also cleans up its child processes."""
import argparse
import os
import signal
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--timeout", type=float, default=180)
    parser.add_argument("command", nargs=argparse.REMAINDER)
    args = parser.parse_args()
    command = args.command
    if command and command[0] == "--":
        command = command[1:]
    if not command or args.timeout <= 0:
        parser.error("provide a command and a positive timeout")
    kwargs = {"start_new_session": True} if os.name != "nt" else {
        "creationflags": subprocess.CREATE_NEW_PROCESS_GROUP}
    process = subprocess.Popen(command, **kwargs)
    job = None
    if os.name == "nt":
        from windows_job import ProcessJob
        job = ProcessJob(process)
    try:
        result = process.wait(timeout=args.timeout)
        if result < 0:
            print(f"Test process terminated by signal {-result}: {command[0]}",
                  file=sys.stderr, flush=True)
        return result
    except subprocess.TimeoutExpired:
        print(f"Test watchdog expired after {args.timeout:g}s: {command[0]}",
              file=sys.stderr, flush=True)
        if os.name == "nt":
            job.terminate()
        else:
            try:
                os.killpg(process.pid, signal.SIGKILL)
            except ProcessLookupError:
                pass
        process.wait()
        return 124
    finally:
        if job is not None:
            job.close()


if __name__ == "__main__":
    sys.exit(main())

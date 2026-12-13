"""Run the reader/IO regressions against an ordinary multithreaded XSB."""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
CASES = ("string_threads", "canonical_threads", "read_flags", "read_error_locks",
         "read_operators", "stream_lookup", "stream_property_race", "string_stream_cleanup")


def check(engine, work, module, goal, marker):
    query = (f"catch(((compile(mt_test_support),compile({module}),[{module}],"
             f"{module}:{goal}) -> halt(0) ; halt(1)),E,(writeln(E),halt(1))).")
    subprocess.run([sys.executable, str(HERE.parent / "run_verified.py"), "--timeout", "180",
                    "--expect", marker, "--forbid", "Error (thread ", "--", str(engine),
                    "--quietload", "--nobanner", "--noprompt", "-e", query],
                   cwd=work, check=True)


def main():
    if len(sys.argv) != 2:
        sys.exit("Usage: test_reader_io.py /path/to/mt-xsb")
    engine = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix="xsb-reader-io-") as folder:
        work = Path(folder)
        for module in (*CASES, "reader_io_workers", "mt_test_support"):
            for ext in (".P", ".H"):
                shutil.copy(HERE / (module + ext), work)
        shutil.copy(HERE / "process_child.py", work)
        (work / "preserve.txt").write_text("preserved.\n")
        for module in CASES:
            check(engine, work, module, "test", module + "_ok")
            # These two long entries repeat the short test and its marker.
            suffix = "_ok" if module in ("string_threads", "canonical_threads") else "_long_ok"
            check(engine, work, module, "test_long", module + suffix)
        python = Path(sys.executable).as_posix().replace("'", "''")
        check(engine, work, "reader_io_workers", f"test('{python}')", "reader_io_workers_ok")


if __name__ == "__main__":
    main()

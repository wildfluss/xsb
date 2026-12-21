"""Check native resource reclamation across 1,000 exact-result joins."""
import ctypes
import os
from pathlib import Path
import queue
import shutil
import subprocess
import sys
import tempfile
import threading
import time


def main():
    if os.name != "nt" and not sys.platform.startswith(("linux", "darwin")):
        print("Native join resource check unsupported on this platform", flush=True)
        return 1
    parent = Path(__file__).resolve().parent
    with tempfile.TemporaryDirectory(prefix="xsb-native-join-", dir=parent) as folder:
        fixture = Path(folder)
        for name in ("native_join_threads.P", "native_join_threads.H",
                     "mt_test_support.P", "mt_test_support.H"):
            shutil.copyfile(parent / name, fixture / name)
        goal = ("catch(((compile(mt_test_support),compile(native_join_threads),"
                "[native_join_threads],native_join_threads:test) -> halt(0) ; "
                "halt(1)),E,(writeln(E),halt(1))).")
        process = subprocess.Popen(
            [sys.argv[1], "--noprompt", "--quietload", "--nobanner",
             "--max_threads", "8", "-e", goal],
            cwd=fixture, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, bufsize=1)
        lines = queue.Queue()

        def read_output():
            for line in process.stdout:
                print(line, end="", flush=True)
                lines.put(line.rstrip("\r\n"))
            lines.put(None)

        reader = threading.Thread(target=read_output, daemon=True)
        reader.start()
        native_handle = None
        if os.name == "nt":
            kernel = ctypes.WinDLL("kernel32", use_last_error=True)
            kernel.OpenProcess.argtypes = [ctypes.c_uint32, ctypes.c_int, ctypes.c_uint32]
            kernel.OpenProcess.restype = ctypes.c_void_p
            kernel.GetProcessHandleCount.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
            kernel.GetProcessHandleCount.restype = ctypes.c_int
            kernel.CloseHandle.argtypes = [ctypes.c_void_p]
            native_handle = kernel.OpenProcess(0x1040, False, process.pid)
            if not native_handle:
                process.kill()
                process.wait()
                raise ctypes.WinError(ctypes.get_last_error())

        def snapshot():
            if os.name == "nt":
                count = ctypes.c_uint32()
                if not kernel.GetProcessHandleCount(native_handle, ctypes.byref(count)):
                    raise ctypes.WinError(ctypes.get_last_error())
                return {"handles": count.value}
            if sys.platform == "darwin":
                deadline = time.monotonic() + 5
                while True:
                    descriptors = subprocess.check_output(
                        ["/usr/sbin/lsof", "-nP", "-p", str(process.pid)], text=True)
                    if "FD unavailable" not in descriptors:
                        break
                    if time.monotonic() >= deadline:
                        raise RuntimeError("macOS lsof could not resolve a descriptor")
                    os.sched_yield()
                threads = subprocess.check_output(
                    ["/bin/ps", "-M", "-p", str(process.pid)], text=True)
                return {"lsof_rows": len(descriptors.splitlines()) - 1,
                        "thread_rows": len(threads.splitlines()) - 1}
            path = Path(f"/proc/{process.pid}")
            return {"fds": len(list((path / "fd").iterdir())),
                    "tasks": len(list((path / "task").iterdir()))}

        def wait_for(marker):
            deadline = time.monotonic() + 120
            while True:
                line = lines.get(timeout=max(0.01, deadline - time.monotonic()))
                if line is None:
                    raise RuntimeError(f"XSB exited before {marker}: {process.wait()}")
                if line == marker:
                    return

        try:
            wait_for("native_join_before")
            before = snapshot()
            print(f"Native join baseline: {before}", flush=True)
            (fixture / "native_join_before").touch()
            wait_for("native_join_after")
            after = snapshot()
            print(f"Native join final: {after}", flush=True)
            (fixture / "native_join_after").touch()
            wait_for("native_join_ok")
            status = process.wait(timeout=10)
            reader.join(timeout=2)
            if status or before != after:
                print(f"Native join cleanup failed: exit={status}", flush=True)
                return 1
            print("native_join_cleanup_ok", flush=True)
            return 0
        except (RuntimeError, queue.Empty, subprocess.TimeoutExpired) as error:
            print(f"Native join cleanup failed: {error or 'gate timeout'}", flush=True)
            return 1
        finally:
            if process.poll() is None:
                process.kill()
                process.wait()
            if native_handle:
                kernel.CloseHandle(native_handle)


if __name__ == "__main__":
    raise SystemExit(main())

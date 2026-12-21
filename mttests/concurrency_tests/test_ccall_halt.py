"""Verify C-callable worker results and quiescent native resource equality."""
import ctypes
import os
from pathlib import Path
import queue
import subprocess
import sys
import tempfile
import threading
import time


def main():
    if len(sys.argv) != 4:
        raise SystemExit("usage: test_ccall_halt.py XSB_BINARY C_FIXTURE MODE")
    if os.name != "nt" and not sys.platform.startswith(("linux", "darwin")):
        raise SystemExit("C-callable native resource check unsupported")

    xsb = Path(sys.argv[1]).resolve()
    executable = Path(sys.argv[2]).resolve()
    mode = sys.argv[3]
    install_dir = xsb.parents[3]
    with tempfile.TemporaryDirectory(prefix="xsb-ccall-halt-", dir=xsb.parents[4]) as folder:
        gate_dir = Path(folder)
        process = subprocess.Popen(
            [str(executable), str(install_dir), mode, str(gate_dir)],
            cwd=gate_dir, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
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
                    raise RuntimeError(f"C-callable fixture exited before {marker}: {process.wait()}")
                if line == marker:
                    return

        try:
            wait_for("ccall_halt_before")
            before = snapshot()
            print(f"C-callable baseline: {before}", flush=True)
            (gate_dir / "ccall_halt_before").touch()
            wait_for("ccall_halt_after")
            after = snapshot()
            print(f"C-callable final: {after}", flush=True)
            (gate_dir / "ccall_halt_after").touch()
            wait_for(f"ccall_halt_{mode}_ok")
            status = process.wait(timeout=10)
            reader.join(timeout=2)
            if status or before != after:
                raise RuntimeError(f"native cleanup mismatch: exit={status}, before={before}, after={after}")
            print(f"ccall_halt_{mode}_verified", flush=True)
            return 0
        except (RuntimeError, queue.Empty, subprocess.TimeoutExpired) as error:
            print(f"C-callable check failed: {error or 'gate timeout'}", flush=True)
            return 1
        finally:
            if process.poll() is None:
                process.kill()
                process.wait()
            if native_handle:
                kernel.CloseHandle(native_handle)


if __name__ == "__main__":
    raise SystemExit(main())

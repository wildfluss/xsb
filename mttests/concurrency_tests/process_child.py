"""Child used to verify spawn_process argument quoting and all three streams."""
import sys

number = int(sys.argv[1])
assert sys.argv[2:] == ["", "space argument", '"quoted', "trailing " + chr(92)]
assert sys.stdin.readline() == f"input({number}).\n"
assert sys.stdin.read() == ""
print(f"child({number}).")
print(f"child_error({number}).", file=sys.stderr)

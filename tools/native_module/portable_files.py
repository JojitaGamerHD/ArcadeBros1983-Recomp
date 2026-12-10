"""Stage the public module headers and compress the finished portable directory."""
from pathlib import Path
import subprocess
import sys
import zipfile


def trim(kit: Path, resource: str) -> None:
    # All input paths in the dependency list are relative to this fresh kit.
    # module_entry.c includes both protocol.h and cyc_recomp.h, the interface
    # included by every translation unit emitted for the supported cartridge.
    include = Path("compiler/lib/clang") / resource / "include"
    output = subprocess.check_output(
        [str(kit / "compiler/bin/clang.exe"), "--no-default-config",
         "--target=x86_64-pc-windows-msvc", "-std=c11", "-ffreestanding",
         "-nostdinc", "-isystem", str(include), "-I", "sdk/runner/cyc",
         "-I", "sdk/runner/include", "-I", ".", "-M", "-MT", "module",
         "module_entry.c"], cwd=kit, text=True,
    )
    target, files = output.replace("\\\n", " ").split(":", 1)
    if target != "module":
        raise ValueError("Unexpected compiler dependency list")
    required = {kit / name for name in files.split()}
    if not all(path.is_file() and path.resolve().is_relative_to(kit) for path in required):
        raise ValueError("Compiler reported a missing or external dependency")
    for directory in (kit / "sdk", kit / include):
        for path in directory.rglob("*"):
            if path.is_file() and path not in required:
                path.unlink()
        for path in sorted(directory.rglob("*"), reverse=True):
            if path.is_dir() and not any(path.iterdir()):
                path.rmdir()


def archive(root: Path, destination: Path) -> None:
    with zipfile.ZipFile(destination, "x", zipfile.ZIP_DEFLATED, compresslevel=9) as package:
        for file in sorted(root.rglob("*")):
            if file.is_file():
                package.write(file, file.relative_to(root.parent))


if __name__ == "__main__":
    action, root, arg = sys.argv[1:]
    if action == "headers":
        trim(Path(root).resolve(), arg)
    elif action == "zip":
        archive(Path(root), Path(arg))
    else:
        raise ValueError(f"Unknown operation: {action}")

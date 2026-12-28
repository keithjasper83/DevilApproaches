"""Run the routine Devil Approaches development workflows locally."""

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import re
import shutil
import socket
import subprocess
import sys
import time
from datetime import datetime, timezone
from urllib.error import URLError
from urllib.request import Request, urlopen
from uuid import uuid4
from xml.etree import ElementTree


ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "unreal/DevilApproaches/DevilApproaches.uproject"
DEFAULT_RUNS = Path(os.environ.get("LOCALAPPDATA", str(Path.home()))) / "DevilApproaches/DevRuns"
SUITES = {
    "terrain": "test_world_tile_hover.py",
    "sidebar": "test_variant_c_sidebar.py",
    "eyes": "test_crew_first_person.py",
    "display": "test_display_options.py",
}
IMPORTERS = {
    "heart": "ue5_import_heart_materials.py",
    "rigs": "ue5_import_rigged_fbx.py",
    "sfx": "ue5_import_sfx_wavs.py",
}


def run(*command: str | Path, env: dict | None = None) -> None:
    args = [str(part) for part in command]
    print(subprocess.list2cmdline(args), flush=True)
    subprocess.run(args, cwd=ROOT, env=env, check=True)


def engine_path(args) -> Path:
    if args.engine:
        candidates = [args.engine]
    elif os.environ.get("DEVIL_UE_ROOT"):
        candidates = [Path(os.environ["DEVIL_UE_ROOT"])]
    else:
        candidates = [Path.home() / "Epic Games/UE_5.9", Path("C:/Program Files/Epic Games/UE_5.9")]
    for candidate in candidates:
        if (candidate / "Engine/Binaries/Win64/UnrealEditor.exe").is_file():
            return candidate.resolve()
    raise RuntimeError("UE 5.9 was not found. Set DEVIL_UE_ROOT or pass --engine before the command.")


def batch(path: Path, *arguments: str) -> None:
    # Pass arguments through the environment so PowerShell does not parse host paths as code.
    env = os.environ | {"DEVIL_BATCH_PATH": str(path), "DEVIL_BATCH_ARGS": json.dumps(arguments)}
    run("powershell.exe", "-NoProfile", "-Command",
        "$a = @(ConvertFrom-Json $env:DEVIL_BATCH_ARGS); & $env:DEVIL_BATCH_PATH @a; exit $LASTEXITCODE", env=env)


def build(args, index: bool = False) -> None:
    flags = ()
    if index:
        flags = ("-OutputDir=" + str(ROOT), "-Include=.../DevilApproaches/Source/...",
                 "-NoExecCodeGenActions", "-Compiler=VisualStudio2026")
    batch(engine_path(args) / "Engine/Build/BatchFiles/Build.bat",
          *(("-Mode=GenerateClangDatabase",) if index else ()),
          "DevilApproachesEditor", "Win64", "Development", f"-Project={PROJECT}", "-WaitMutex", *flags)


def check(args) -> None:
    if args.profile in {"quick", "all"}:
        run(sys.executable, "tests/test_unified_overhaul_acceptance.py", "--static")
    if args.profile in {"core", "all"}:
        run("wsl.exe", "--cd", ROOT, "--exec", "bash", "tools/run_core_tests.sh")
    if args.profile in {"content", "all"}:
        for script in ("validate_manifests.py", "validate_cinematic.py", "validate_audio.py"):
            run(sys.executable, "tools/" + script)


def read_api(port: int, route: str = "state") -> dict:
    with urlopen(f"http://127.0.0.1:{port}/api/{route}", timeout=2) as response:
        return json.load(response)


def post_command(port: int, command: str) -> dict:
    payload = json.dumps({"command": command}).encode("utf-8")
    request = Request(
        f"http://127.0.0.1:{port}/api/command",
        data=payload,
        headers={"Content-Type": "application/json"},
        method="POST",
    )
    with urlopen(request, timeout=2) as response:
        return json.load(response)


def port_owner(port: int) -> int | None:
    output = subprocess.check_output(["netstat.exe", "-ano", "-p", "TCP"], text=True, errors="replace")
    return next((int(fields[4]) for line in output.splitlines() if len(fields := line.split()) == 5
                 and fields[0] == "TCP" and fields[1].endswith(f":{port}") and fields[2] == "0.0.0.0:0"), None)


def free_port() -> int:
    with socket.socket() as server:
        server.bind(("127.0.0.1", 0))
        return server.getsockname()[1]


def read_run(args, *, live: bool = False) -> tuple[Path, dict]:
    if args.run:
        if Path(args.run).name != args.run or args.run in {".", ".."}:
            raise RuntimeError("--run must be a run ID, not a directory path.")
        record = args.runs / args.run / "run.json"
    else:
        record = max(args.runs.glob("*/run.json"), default=None)
        if record is None:
            raise RuntimeError("No run record. Start one with launch.")
    metadata = json.loads(record.read_text(encoding="utf-8"))
    if live and port_owner(metadata["port"]) != metadata["pid"]:
        raise RuntimeError(f"Run {record.parent.name} no longer owns its runtime port.")
    return record.parent, metadata


def launch(args) -> None:
    if args.suite in {"sidebar", "display", "playthrough"} and args.profile != "input":
        raise RuntimeError(f"{args.suite} expects --profile input.")
    if args.build:
        build(args)
    editor = engine_path(args) / "Engine/Binaries/Win64/UnrealEditor.exe"
    run_id = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ-") + uuid4().hex[:6]
    output = args.runs / run_id
    output.mkdir(parents=True)
    profile = "fullscreen" if args.profile == "review" else "windowed"
    width, height = (2560, 1440) if args.profile == "review" else (1600, 900)
    port = free_port()
    process = subprocess.Popen(
        [str(editor), str(PROJECT), "-game", f"-{profile}", f"-ResX={width}", f"-ResY={height}",
         f"-DevilApiPort={port}", f"-UserDir={output / 'game'}"],
        cwd=ROOT, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
        creationflags=subprocess.CREATE_NEW_PROCESS_GROUP,
    )
    metadata = {"pid": process.pid, "port": port, "profile": args.profile, "size": [width, height]}
    (output / "run.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    print(f"Run {run_id} on loopback port {port}. Evidence directory {output}", flush=True)
    menu_started = False
    deadline = time.monotonic() + args.timeout
    while time.monotonic() < deadline:
        if process.poll() is not None:
            raise RuntimeError(f"Game exited with {process.returncode}. Run crash --run {run_id}.")
        if port_owner(port) == process.pid:
            try:
                state = read_api(port)
                if state.get("menuFlowPhase") == "MainMenu" and not menu_started:
                    post_command(port, "menu start")
                    menu_started = True
                    time.sleep(0.5)
                    continue
                layout = state["uiLayout"]
                if (state.get("menuFlowPhase", "InGame") == "InGame"
                        and layout["topBarRect"]["w"] and layout["viewportWidth"] and layout["viewportHeight"]):
                    actual = [layout["viewportWidth"], layout["viewportHeight"]]
                    if actual != [width, height]:
                        raise RuntimeError(f"Run {run_id} opened at {actual}, expected {[width, height]}.")
                    print(f"Ready at {width}x{height}")
                    if args.suite:
                        args.run = run_id
                        activate_game(process.pid)
                        verify(args)
                    return
            except (URLError, TimeoutError):
                pass
        time.sleep(0.5)
    raise RuntimeError(f"HUD did not become ready within {args.timeout}s. Run crash --run {run_id}.")


def foreground(pid: int):
    import ctypes
    from ctypes import wintypes

    user32 = ctypes.windll.user32
    user32.SetProcessDPIAware()
    user32.GetForegroundWindow.restype = wintypes.HWND
    window = user32.GetForegroundWindow()
    foreground_pid = wintypes.DWORD()
    user32.GetWindowThreadProcessId(window, ctypes.byref(foreground_pid))
    if foreground_pid.value != pid:
        raise RuntimeError(f"Bring the game for PID {pid} to the foreground before running native input or capture.")
    return user32, window


def activate_game(pid: int) -> None:
    """Activate only the game explicitly launched for a native test."""
    import ctypes
    from ctypes import wintypes

    try:
        foreground(pid)
        return
    except RuntimeError:
        pass
    user32 = ctypes.windll.user32
    windows = []

    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def find_window(hwnd, _):
        owner = wintypes.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value == pid and user32.IsWindowVisible(hwnd):
            title = ctypes.create_unicode_buffer(256)
            user32.GetWindowTextW(hwnd, title, len(title))
            if title.value.startswith("DevilApproaches ("):
                windows.append(hwnd)
                return False
        return True

    user32.EnumWindows(find_window, 0)
    if len(windows) == 1:
        hwnd = windows[0]
        if not user32.SetForegroundWindow(hwnd):
            fg = user32.GetForegroundWindow()
            cur_tid = ctypes.windll.kernel32.GetCurrentThreadId()
            fg_tid = user32.GetWindowThreadProcessId(fg, None) if fg else 0
            attached = bool(fg_tid and fg_tid != cur_tid and user32.AttachThreadInput(cur_tid, fg_tid, True))
            try:
                user32.BringWindowToTop(hwnd)
                if not user32.SetForegroundWindow(hwnd):
                    user32.keybd_event(0x12, 0x38, 0, 0)
                    user32.keybd_event(0x12, 0x38, 2, 0)
                    user32.SetForegroundWindow(hwnd)
            finally:
                if attached:
                    user32.AttachThreadInput(cur_tid, fg_tid, False)
        time.sleep(0.3)
    foreground(pid)


def capture(args) -> None:
    import ctypes
    from ctypes import wintypes

    sys.path.insert(0, str(ROOT / "tests"))
    from test_variant_c_sidebar import _capture_client_screenshot

    output, metadata = read_run(args, live=True)
    user32, window = foreground(metadata["pid"])
    bounds, origin = wintypes.RECT(), wintypes.POINT()
    if not user32.GetClientRect(window, ctypes.byref(bounds)) or not user32.ClientToScreen(window, ctypes.byref(origin)):
        raise RuntimeError("Could not resolve the game client rectangle.")
    if not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_-]*", args.name):
        raise RuntimeError("Use a capture name containing only letters, numbers, dashes and underscores.")
    extension = "webp" if args.action == "record" else "png"
    dest = output / "evidence" / f"{args.name}.{extension}"
    if dest.exists():
        raise RuntimeError(f"{dest} already exists. Choose another capture name.")
    dest.parent.mkdir(parents=True, exist_ok=True)
    if args.action == "record":
        try:
            from PIL import Image, ImageGrab, features
        except ImportError as error:
            raise RuntimeError("Recording needs Pillow. Install it with python -m pip install Pillow.") from error
        if not features.check("webp"):
            raise RuntimeError("This Pillow installation lacks WebP support.")
        if not 0.5 <= args.seconds <= 12 or not 4 <= args.fps <= 24:
            raise RuntimeError("Use 0.5–12 seconds and 4–24 frames per second.")
        width, height = bounds.right, bounds.bottom
        scaling = min(1.0, 1280 / width)
        size = (round(width * scaling), round(height * scaling))
        box = (origin.x, origin.y, origin.x + width, origin.y + height)
        start = time.monotonic()
        frames, samples = [], []
        for index in range(round(args.seconds * args.fps)):
            time.sleep(max(0, start + index / args.fps - time.monotonic()))
            if user32.GetForegroundWindow() != window:
                raise RuntimeError("Game lost focus during recording.")
            samples.append(time.monotonic())
            frame = ImageGrab.grab(bbox=box, all_screens=True).convert("RGB")
            frames.append(frame.resize(size, Image.Resampling.LANCZOS) if scaling < 1 else frame)
        duration_ms = [max(1, round((end - begin) * 1000)) for begin, end in zip(samples, samples[1:])]
        frames[0].save(dest, save_all=True, append_images=frames[1:],
                       duration=[*duration_ms, round(1000 / args.fps)], loop=0, quality=85)
        print(f"Recorded {len(frames)} frames at {size[0]}x{size[1]}.")
    else:
        _capture_client_screenshot(user32, window, origin.x, origin.y, bounds.right, bounds.bottom, dest)
    print(dest)


def verify(args) -> None:
    output, metadata = read_run(args, live=True)
    foreground(metadata["pid"])
    screenshot_dir = output / "evidence"
    command = [sys.executable]
    if args.suite == "playthrough":
        command.extend(("tests/test_deephold_playthrough.py", str(metadata["port"]),
                        "--save-file", output / "game/Saved/DevilApproaches_QuickSave.bin"))
    else:
        command.extend(("tests/" + SUITES[args.suite], str(metadata["port"])))
    if args.suite in {"sidebar", "display", "playthrough"} and metadata["profile"] != "input":
        raise RuntimeError(f"{args.suite} expects a run started with launch --profile input.")
    if args.suite == "display" and args.native_size:
        command.extend(("--native-size", *map(str, args.native_size)))
    if args.suite == "display" and args.monitor_switch:
        command.append("--check-monitor-switch")
    checked_at = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    record = output / f"check-{args.suite}-{checked_at}.json"
    result = {"suite": args.suite, "started_utc": checked_at, "viewport": metadata["size"], "status": "running"}
    record.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    try:
        run(*command, "--screenshot-dir", screenshot_dir)
    except subprocess.CalledProcessError as error:
        result.update(status="failed", exit_code=error.returncode)
        raise
    else:
        result.update(status="passed", exit_code=0)
    finally:
        record.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(f"Verification record {record}")


def status(args) -> None:
    output, metadata = read_run(args)
    listening = port_owner(metadata["port"]) == metadata["pid"]
    print(json.dumps({"run": output.name, **metadata, "listening": listening}))
    for record in sorted(output.glob("check-*.json")):
        print(json.dumps(json.loads(record.read_text(encoding="utf-8"))))
    if listening:
        state = read_api(metadata["port"])
        print(json.dumps({key: state[key] for key in ("outcome", "simTimeSeconds", "crewCount", "dungeonHeartHP")}))


def crash(args) -> None:
    saved = args.saved or [PROJECT.parent / "Saved", *(path.parent / "game/Saved" for path in args.runs.glob("*/run.json"))]
    if args.run:
        output, _ = read_run(args)
        saved = [output / "game/Saved", *args.saved]
    reports = [path for folder in saved for path in (folder / "Crashes").glob("*/CrashContext.runtime-xml")]
    logs = [path for folder in saved for path in (folder / "Logs").glob("DevilApproaches*.log")]
    if not reports and not logs:
        raise RuntimeError("No game log or crash report in these Saved directories.")
    for label, candidates in (("crash", reports), ("game log", logs)):
        if not candidates:
            print(f"No {label} found.")
            continue
        latest = max(candidates, key=lambda path: path.stat().st_mtime_ns)
        print(f"Latest {label} {datetime.fromtimestamp(latest.stat().st_mtime, timezone.utc).isoformat()} {latest}")
        if label == "crash":
            props = ElementTree.parse(latest).getroot().find("RuntimeProperties")
            if props is not None:
                for key in ("CrashType", "ErrorMessage", "ProcessId"):
                    print(f"  {key} {props.findtext(key, '')}")
        else:
            text = latest.read_text(encoding="utf-8", errors="replace").splitlines()
            markers = [line for line in text if re.search(r"Fatal error|Unhandled Exception|DXGI_ERROR|LogExit:", line)]
            for line in [*markers[-4:], *text[-1:]]:
                print(" ", line)
    print("The latest report and latest game log can belong to different runs. Check their timestamps and paths.")


def stop(args) -> None:
    _, metadata = read_run(args, live=True)
    env = os.environ | {"DEVIL_RUN_PID": str(metadata["pid"])}
    run("powershell.exe", "-NoProfile", "-Command",
        "$ErrorActionPreference = 'Stop'; $p = Get-Process -Id ([int]$env:DEVIL_RUN_PID); "
        "if ($p.ProcessName -ne 'UnrealEditor' -or !$p.CloseMainWindow()) { throw 'Could not close the recorded game.' }; "
        "if (!$p.WaitForExit(12000)) { throw 'Game did not exit after the close request.' }", env=env)


def import_assets(args) -> None:
    editor = engine_path(args) / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
    script = ROOT / "tools" / IMPORTERS[args.lane]
    command = (str(editor), str(PROJECT), "-run=pythonscript", f"-script={script}",
               "-unattended", "-nopause", "-nosplash", "-nullrhi")
    if not args.apply:
        print(subprocess.list2cmdline(command))
        return
    run(sys.executable, "tools/validate_manifests.py")
    if args.lane == "sfx":
        run(sys.executable, "tools/validate_audio.py")
    run(*command)
    run(sys.executable, "tests/test_unified_overhaul_acceptance.py", "--static")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--engine", type=Path)
    cli.add_argument("--runs", type=Path, default=DEFAULT_RUNS)
    commands = cli.add_subparsers(dest="action", required=True)
    commands.add_parser("preflight", help="Show the local engine, project and tooling")
    commands.add_parser("build", help="Build the Windows Development editor target")
    checks = commands.add_parser("check", help="Run existing validators without starting Unreal")
    checks.add_argument("profile", choices=("quick", "core", "content", "all"), default="quick", nargs="?")
    start = commands.add_parser("launch", help="Start a new isolated Windows game and wait for the HUD")
    start.add_argument("--profile", choices=("review", "input"), default="review")
    start.add_argument("--build", action="store_true")
    start.add_argument("--verify", dest="suite", choices=(*SUITES, "playthrough"))
    start.add_argument("--native-size", type=int, nargs=2)
    start.add_argument("--monitor-switch", action="store_true")
    start.add_argument("--timeout", type=float, default=75)
    run_actions = {
        "verify": "Run a named native check on the selected game",
        "capture": "Save a client-area PNG",
        "record": "Record a short silent animation review clip",
        "status": "Show the active game and saved verification results",
        "crash": "Find the latest crash report and game log",
        "stop": "Close a toolkit-owned game gracefully",
    }
    for action, help_text in run_actions.items():
        sub = commands.add_parser(action, help=help_text)
        sub.add_argument("--run", help="Run ID, defaults to the newest run")
        if action == "verify":
            sub.add_argument("suite", choices=(*SUITES, "playthrough"))
            sub.add_argument("--native-size", type=int, nargs=2)
            sub.add_argument("--monitor-switch", action="store_true")
        elif action in {"capture", "record"}:
            sub.add_argument("name")
            if action == "record":
                sub.add_argument("--seconds", type=float, default=4)
                sub.add_argument("--fps", type=int, default=15)
        elif action == "crash":
            sub.add_argument("--saved", action="append", type=Path, default=[])
    index = commands.add_parser("index", help="Refresh the checked-in symbol index and optionally the Unreal compile database")
    index.add_argument("--compile-db", action="store_true")
    index.add_argument("--check", action="store_true")
    assets = commands.add_parser("import-assets", help="Show or run an existing scoped Unreal importer")
    assets.add_argument("lane", choices=IMPORTERS)
    assets.add_argument("--apply", action="store_true", help="Run the importer and update Unreal Content assets")
    package = commands.add_parser("package", help="Build and cook locally to a specified new archive directory")
    package.add_argument("--archive", type=Path, required=True)
    args = cli.parse_args()
    try:
        if args.action == "preflight":
            print(json.dumps({"project": str(PROJECT), "ue": str(engine_path(args)), "run_root": str(args.runs),
                              "python": sys.executable, "wsl": shutil.which("wsl.exe")}, indent=2))
        elif args.action == "index":
            run(sys.executable, "tools/generate_symbol_index.py", *(("--check",) if args.check else ()))
            if args.compile_db and not args.check:
                build(args, index=True)
        elif args.action == "package":
            archive = args.archive.resolve()
            if archive.exists() and (not archive.is_dir() or any(archive.iterdir())):
                raise RuntimeError("Choose a new or empty package archive directory.")
            run(sys.executable, "tests/test_unified_overhaul_acceptance.py", "--static")
            batch(engine_path(args) / "Engine/Build/BatchFiles/RunUAT.bat", "BuildCookRun", f"-project={PROJECT}",
                  "-platform=Win64", "-clientconfig=Development", "-build", "-cook", "-stage", "-pak",
                  "-archive", f"-archivedirectory={archive}", "-unattended", "-utf8output", "-nocompileeditor")
            executables = sorted(archive.rglob("DevilApproaches.exe"))
            if not executables:
                raise RuntimeError(f"Unreal reported success but no DevilApproaches.exe was found under {archive}.")
            for executable in executables:
                print(executable)
        else:
            {"build": build, "check": check, "launch": launch, "verify": verify, "capture": capture,
             "record": capture, "status": status, "crash": crash, "stop": stop, "import-assets": import_assets}[args.action](args)
    except subprocess.CalledProcessError as error:
        cli.exit(error.returncode or 1, f"Command failed with exit code {error.returncode}.\n")
    except (OSError, RuntimeError, ValueError, ElementTree.ParseError) as error:
        cli.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()

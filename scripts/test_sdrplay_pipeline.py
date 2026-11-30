#!/usr/bin/env python3
"""Exercise the installed Linux module or the Windows ZIP under Wine with a mock RSP2."""
import argparse
import array
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import time
import zipfile

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--windows", action="store_true")
parser.add_argument("--api-include", default=os.environ.get("SDRPLAY_API_INCLUDE", "/usr/local/include"))
args = parser.parse_args()
env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", SDL_RENDER_DRIVER="software")

with tempfile.TemporaryDirectory(prefix="atv-sdrplay-") as directory:
    work = Path(directory)

    def run(command, **kwargs):
        return subprocess.run(command, cwd=work, env=env, timeout=90, **kwargs)

    run([root/"build/atv-tx", "--output", "pal.cf32", "--rate", "8000000", "--seconds", ".04"], check=True)
    tx = array.array("f", (work/"pal.cf32").read_bytes())
    shorts = array.array("h", (round(x*32768) for x in tx))
    (work/"pal.cs16").write_bytes(shorts.tobytes())
    expected = array.array("f", (x/32768 for x in shorts)).tobytes()

    if args.windows:
        env.update(WINEPREFIX=str(work/"wine"), WINEDEBUG="-all")
        env.update(SDL_VIDEODRIVER="windows", SDL_DISPLAY_USABLE_BOUNDS="0,0,1024,768")
        run(["wineboot", "-u"], check=True)
        with zipfile.ZipFile(root/"build/windows/atv-receiver-windows-x64.zip") as archive:
            archive.extractall(work)
        receiver = ["wine", work/"atv-receiver-windows-x64/atv-rx.exe"]
    else:
        receiver = [root/"build/atv-rx"]
        env["LD_LIBRARY_PATH"] = str(work) + os.pathsep + env.get("LD_LIBRARY_PATH", "")

    receiver += ["--no-config", "--no-wizard", "--sdrplay", "--args", "serial=ATVTEST",
                 "--rsp2-antenna", "Antenna B", "--frequency", "435000000", "--gain", "30",
                 "--video-deemphasis", "off", "--record", "out.cf32", "--record-seconds", ".04",
                 "--seconds", "3", "--snapshot", "out.bmp"]
    if args.windows:
        # The packaged GUI opens a modal error box. Inspect its log and close
        # only this disposable receiver process once the diagnostic is visible.
        logs = work/"wine/drive_c/users"
        with subprocess.Popen(receiver, cwd=work, env=env) as missing:
            try:
                for _ in range(300):
                    log = next(logs.glob("*/AppData/Roaming/PE1ITR/ATV Receiver/atv-rx.log"), None)
                    if log and "Install SDRplay Hardware API 3.15" in log.read_text():
                        break
                    time.sleep(.1)
                else:
                    raise AssertionError("Missing vendor API diagnostic")
            finally:
                missing.terminate()
        run(["wine", "reg", "add", r"HKLM\SOFTWARE\SDRplay\Service\API",
             "/v", "Install_Dir", "/t", "REG_SZ", "/d", r"C:\SDRplay Test API", "/f"], check=True)
        api = work/"wine/drive_c/SDRplay Test API/x64/sdrplay_api.dll"
        api.parent.mkdir(parents=True)
        compiler = ["x86_64-w64-mingw32-gcc", "-DSTATIC_LIB"]
    else:
        compiler = ["cc", "-fPIC"]
        api = work/"libsdrplay_api.so.3"
    run([*compiler, "-std=c11", "-shared", "-pthread", "-D_POSIX_C_SOURCE=200809L",
         "-idirafter", args.api_include, root/"scripts/test_sdrplay_api.c", "-o", api], check=True)
    result = run(receiver, stderr=subprocess.PIPE, text=True)
    report = log.read_text() if args.windows else result.stderr
    print(report, flush=True)
    assert result.returncode == 0
    assert "detected RSP2" in report and "SDRplay first CF32 block:" in report
    if args.windows:
        assert report.count("sdrplay\\sdrPlaySupport.dll") == 1
    assert re.search(r"Displayed fields: [1-9]\d*;", report)
    # Stream activation may skip initial packets. Require an entire contiguous
    # period of the test card, with exactly the driver's CS16-to-CF32 scaling.
    recorded = (work/"out.cf32").read_bytes()
    assert len(recorded) == len(expected) and recorded in expected*2
    # Check the A's white stroke and dark counter, and the grayscale staircase
    # in the displayed ATV test card, using the receiver's scaled BMP output.
    bmp = (work/"out.bmp").read_bytes()
    offset, = struct.unpack_from("<I", bmp, 10)
    width, height = struct.unpack_from("<ii", bmp, 18)
    assert struct.unpack_from("<H", bmp, 28)[0] == 32

    def pixel(x, y):
        return bmp[offset+4*((height-1-int(y*height))*width+int(x*width))]

    assert pixel(.262,.20)>180 and pixel(.29,.20)<60
    ramp = [pixel(x,.62) for x in (.22,.32,.45,.55)]
    assert all(a>b+20 for a,b in zip(ramp,ramp[1:])), ramp
    if not args.windows:
        # Legacy profile from before the model-specific antenna setting.
        # Select hardware 4, update only its antenna, then save and open it.
        (work/"receiver.conf").write_text("mode=demo\n")
        profile = work/"receiver.conf.sdrplay"
        profile.write_text("mode=sdrplay\nargs=serial=ATVTEST\nantenna=TX/RX\n"
                           "rate=8000000\nbandwidth=8000000\nif_bandwidth=6000000\n"
                           "frequency=1435000000\nlo=1000000000\ngain=30\n")
        restored = run([receiver[0], "--config", "receiver.conf", "--terminal-wizard",
                        "--seconds", "1"], input="w\n4\n8\nAntenna B\nw\n\n",
                       text=True, capture_output=True, check=True)
        assert "SDRplay first CF32 block:" in restored.stderr
        assert "video IF: 6.000 MHz" in restored.stderr
        assert "rsp2_antenna=Antenna B" in profile.read_text()
        assert "gain=30\n" in profile.read_text()
    if args.windows:
        run(["wineserver", "-w"], check=True)
    print("320000 complex samples matched. ATV lettering and grayscale staircase decoded.")

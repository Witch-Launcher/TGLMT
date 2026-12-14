import json, os, subprocess, sys

MC = os.path.expanduser("~/Library/Application Support/minecraft")
VER = os.path.join(MC, "versions", "Fabric 1.20.1")
d = json.load(open(os.path.join(VER, "Fabric 1.20.1.json")))

def mp(name, path=None):
    if path:
        return path
    g, a, v = name.split(":")[:3]
    return "/".join(g.split(".")) + f"/{a}/{v}/{a}-{v}.jar"

cp = []
for lib in d.get("libraries", []):
    art = (lib.get("downloads", {}) or {}).get("artifact") or {}
    full = os.path.join(MC, "libraries", mp(lib["name"], art.get("path")))
    if os.path.exists(full):
        cp.append(full)
cp.append(os.path.join(VER, "Fabric 1.20.1.jar"))

java = "/usr/local/Cellar/openjdk@17/17.0.19/libexec/openjdk.jdk/Contents/Home/bin/java"
STAGE = "/tmp/mc-run/natives-stage"
timeout_s = int(sys.argv[1]) if len(sys.argv) > 1 else 70
logpath = sys.argv[2] if len(sys.argv) > 2 else "/tmp/mc-run/run.log"

cmd = [java, "-XstartOnFirstThread", "-Xmx2G", "-Xms512M", "-Xss1M",
       f"-Djava.library.path={STAGE}",
       "-Dorg.lwjgl.system.SharedLibraryExtractPath=" + STAGE,
       "-cp", ":".join(cp), d["mainClass"],
       "--username", "Player", "--version", "Fabric 1.20.1",
       "--gameDir", MC, "--assetsDir", os.path.join(MC, "assets"),
       "--assetIndex", "5", "--uuid", "12345678123456781234567812345678",
       "--accessToken", "null", "--userType", "legacy",
       "--versionType", "release", "--width", "854", "--height", "480"]
env = dict(os.environ)
env["TGLMT_DIAG"] = "1"
env["DYLD_INSERT_LIBRARIES"] = STAGE + "/libtglmt-interpose.dylib"
with open(logpath, "w") as lf:
    proc = subprocess.Popen(cmd, env=env, stdout=lf, stderr=subprocess.STDOUT, cwd=MC)
    print("PID", proc.pid, flush=True)
    try:
        proc.wait(timeout=timeout_s)
        print("EXITED:", proc.returncode, flush=True)
    except subprocess.TimeoutExpired:
        print("TIMEOUT", timeout_s, "running - kill", flush=True)
        proc.kill()
        proc.wait(timeout=10)

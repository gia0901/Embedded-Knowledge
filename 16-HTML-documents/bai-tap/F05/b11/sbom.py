#!/usr/bin/env python3
# Lab 11.5: SBOM tối giản (CycloneDX 1.5 JSON) cho một binary: thư viện động nó dùng -> gói Debian -> phiên bản,
# rồi đối chiếu với phiên bản ứng viên của apt (có bản mới hơn = có thể là bản vá chưa cài). Chạy: python3 sbom.py <binary>
import json, os, re, subprocess, sys
run = lambda *a: subprocess.run(a, capture_output=True, text=True).stdout

def owner(path):   # gói Debian chứa file; Ubuntu 24.04 ghi file ở /usr/lib, ldd in /lib (usrmerge)
    real = os.path.realpath(path)
    for p in (path, "/usr" + path, real, "/usr" + real):
        for l in run("dpkg", "-S", p).splitlines():
            m = re.match(r"([a-z0-9][a-z0-9+.-]*)(:[a-z0-9]+)?: ", l)
            if m and not l.startswith("diversion"): return m.group(1)
    return None

binary = sys.argv[1]
comps = {}
files = [binary] + [m.group(1) for l in run("ldd", binary).splitlines()
                    if (m := re.search(r"=> (\S+)", l) or re.match(r"\s*(/\S+)", l))]
for lib in files:
    pkg = owner(lib)
    if not pkg or pkg in comps: continue
    ver = run("dpkg-query", "-W", "-f=${Version}", pkg)
    pol = run("apt-cache", "policy", pkg)
    cand = (re.search(r"Candidate: (\S+)", pol) or [None, "?"])[1]
    comps[pkg] = {"type": "library", "name": pkg, "version": ver,
                    "purl": f"pkg:deb/ubuntu/{pkg}@{ver}?arch=amd64&distro=ubuntu-24.04",
                    "properties": [{"name": "lib", "value": lib}, {"name": "apt:candidate", "value": cand}]}
bom = {"bomFormat": "CycloneDX", "specVersion": "1.5", "version": 1,
       "metadata": {"component": {"type": "application", "name": binary.split("/")[-1]}},
       "components": list(comps.values())}
json.dump(bom, open(binary.split("/")[-1] + ".cdx.json", "w"), indent=1)
old = [c for c in comps.values() if c["properties"][1]["value"] != c["version"]]
print(f"{binary.split('/')[-1]}.cdx.json: {len(comps)} thành phần, {len(old)} có bản mới hơn trong kho")
for c in (comps.values() if len(comps) <= 5 else old):     # danh sách dài: chỉ in thành phần cần cập nhật
    cand = c["properties"][1]["value"]
    print(f"  {c['name']} {c['version']} -> " + ("mới nhất" if cand == c["version"] else f"có bản {cand}"))

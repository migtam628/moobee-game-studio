"""Collect actual dependency notices from Cargo metadata; not legal clearance."""
import json
import re
import shutil
import sys
from pathlib import Path

def collect(metadata: Path, destination: Path):
    packages = json.loads(metadata.read_text(encoding="utf-8"))["packages"]
    destination.mkdir(parents=True, exist_ok=False)
    result = []
    for package in sorted(packages, key=lambda p: (p["name"], p["version"])):
        name, version = package["name"], package["version"]
        assert re.fullmatch(r"[A-Za-z0-9_-]+", name)
        assert re.fullmatch(r"[A-Za-z0-9.+-]+", version)
        root = Path(package["manifest_path"]).resolve().parent
        declared = package.get("license_file")
        candidates = [p for p in root.iterdir() if re.match(r"^(LICENSE|LICENCE|COPYING|COPYRIGHT|NOTICE)([._-]|$)", p.name, re.I)]
        # Some registry crates keep their license texts in a dedicated subdirectory.
        for folder in (root / "licenses", root / "LICENSES", root / "license", root / "LICENSE", root / "notices"):
            if folder.is_dir() and not folder.is_symlink():
                for p in sorted(folder.iterdir())[:256]:
                    if p.is_file() and not p.is_symlink():
                        candidates.append(p)
        if declared:
            candidates.append(root / declared)
        vcs = {}
        vcs_path = root / ".cargo_vcs_info.json"
        if vcs_path.is_file() and not vcs_path.is_symlink() and vcs_path.stat().st_size <= 4096:
            try:
                candidate_vcs = json.loads(vcs_path.read_text(encoding="utf-8"))
                sha = candidate_vcs.get("git", {}).get("sha1", "")
                if re.fullmatch(r"[a-f0-9]{40}", sha):
                    vcs = {"git_sha": sha, "path_in_vcs": candidate_vcs.get("path_in_vcs", ""), "dirty": bool(candidate_vcs.get("git", {}).get("dirty", False))}
            except (ValueError, OSError, AttributeError, TypeError):
                pass
        files = []
        for candidate in sorted(set(candidates)):
            path = candidate.resolve()
            if not path.is_relative_to(root) or not path.is_file() or path.stat().st_size > 1024 * 1024:
                continue
            relative = path.relative_to(root)
            out = destination / (name + "-" + version) / relative
            out.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(path, out)
            files.append(str(relative))
        result.append({"name":name,"version":version,"source":package.get("source"),"license":package.get("license"),"license_file":declared,"repository":package.get("repository"),"homepage":package.get("homepage"),"vcs":vcs,"notice_files":files,"needs_manual_review":not files or "MPL-" in (package.get("license") or "") or "Unicode-" in (package.get("license") or "")})
    (destination / "inventory.json").write_text(json.dumps(result, indent=2, ensure_ascii=False)+"\n", encoding="utf-8")
    review = [x for x in result if x["needs_manual_review"]]
    for item in review:
        reasons = []
        if not item["notice_files"]: reasons.append("missing-notice")
        if "MPL-" in (item["license"] or ""): reasons.append("MPL-file-level")
        if "Unicode-" in (item["license"] or ""): reasons.append("Unicode-notice")
        item["review_reasons"] = reasons
        print("NOTICE_REVIEW", item["name"], item["version"], item["license"], ",".join(reasons), item["repository"] or "no-upstream", json.dumps(item["vcs"],separators=(",",":")))
    (destination / "inventory.json").write_text(json.dumps(result, indent=2, ensure_ascii=False)+"\n", encoding="utf-8")
    (destination / "manual-review.json").write_text(json.dumps(review, indent=2, ensure_ascii=False)+"\n", encoding="utf-8")
    print("NOTICE_INVENTORY",len(result),"PACKAGES_WITH_FILES",sum(bool(x["notice_files"]) for x in result),"MANUAL_REVIEW",sum(x["needs_manual_review"] for x in result))

if __name__ == "__main__":
    collect(Path(sys.argv[1]), Path(sys.argv[2]))

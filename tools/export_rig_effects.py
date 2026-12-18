"""Export editable zzRig and zzWpn presets to poor_client. Run with the game's root directory."""
import argparse
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1]
assets = root / "Resources"


def export(game, check):
    res = game / "res"
    if not (game / "src/app/game/growth/GrowthEffects.lua").is_file():
        raise SystemExit("Expected the poor_client game root")
    files = {}
    manifest = {}
    for group in ("rig", "weapon"):
        for name in json.loads((root / f"tools/{group}_effects.json").read_text(encoding="utf8")):
            manifest[name] = group
    for name in manifest:
        key = Path(name).stem.split("_", 2)[2]
        doc = json.loads((assets / "json" / name).read_text(encoding="utf8"))
        if doc["version"] != 2 or not doc["emitters"]:
            raise ValueError(name)
        for layer in doc["emitters"]:
            # GrowthEffects stops bursts at 38 ms. Keep the native config alive for resetSystem.
            if not layer["isLoop"]:
                layer["duration"] = 1.5
            source = assets / layer["texName"]
            target = res / "image" / source.name
            if source.name.startswith("rig_"):
                files[target] = source.read_bytes()
            elif not target.exists() or source.read_bytes() != target.read_bytes():
                raise ValueError(f"Missing or different shared texture: {target}")
        files[res / "particle" / manifest[name] / (key + ".par")] = (
            json.dumps(doc, ensure_ascii=False, separators=(",", ":")) + "\n").encode("utf8")
    for path, data in files.items():
        if path.exists() and path.read_bytes() == data:
            continue
        if check:
            raise SystemExit(f"Out of date: {path}")
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    print(f"Rig OK: {len(manifest)} presets, {len(files)-len(manifest)} dedicated textures")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    export(args.game, args.check)


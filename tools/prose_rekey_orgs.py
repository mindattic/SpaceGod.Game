"""US-T1283: writes the approved organisation descriptions again under their stable keys, for Prose to draft.

Data/Prose/org-rekey.json maps each old key (ending in the organisation's serial) to the stable one (LoreKeys). For every
old text in the pending folder (kit pull puts it there) this writes one prose-text/1 draft with the same payload, word for
word, under the new key. It approves, publishes and retires nothing: Prose takes the drafts only once a push has brought
the new entity ids in, and only the owner approves them (docs/PROSE.md, "Re-keying the organisation texts").

    python tools/prose_rekey_orgs.py
"""
import argparse
import json
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--map", type=Path, default=REPO / "Data/Prose/org-rekey.json")
    ap.add_argument("--pending", type=Path, default=REPO / "Data/Prose/pending")
    ap.add_argument("--out", type=Path, default=REPO / "Data/Prose/.kit/org-rekey")
    args = ap.parse_args()

    mapping = json.loads(args.map.read_text(encoding="utf-8"))
    old = {}
    for path in sorted(args.pending.glob("description-org-*.json")):
        text = json.loads(path.read_text(encoding="utf-8"))
        if text["key"] in mapping and text["version"] >= old.get(text["key"], text)["version"]:
            old[text["key"]] = text

    args.out.mkdir(parents=True, exist_ok=True)
    for key, text in old.items():
        new = mapping[key]
        draft = {"schema": "prose-text/1", "id": f"description-{new}", "universe": "spacegod", "kind": "description",
                 "key": new, "about": [new], "speakers": [], "payload": text["payload"]}
        (args.out / f"{draft['id']}.json").write_text(json.dumps(draft, indent=2, ensure_ascii=False) + "\n",
                                                      encoding="utf-8", newline="\n")

    missing = sorted(set(mapping) - set(old))
    print(f"{len(old)} of {len(mapping)} drafts written to {args.out}")
    for key in missing:
        print(f"  no pending text: {key}")
    print(f"next: prose --texts-draft spacegod \"{args.out}\" --batch org-rekey-US-T1283")
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())

"""Turns on CPU access for the kit meshes already imported (US-T1003).

tools/import_usc.py (USC and SSC) and tools/import_starsparrow.py set allow_cpu_access on every mesh they import, so a
packaged build keeps the CPU vertex copy that HullLighting::ExtremesOf and ImportedGeometry read (nav lights, hull
profile, thruster jets). Meshes imported before that have it off; this pass sets it on them in place, without the
source packs or Blender, and saves only the meshes it changed. Run through tools/reflag-kit-cpu-access.ps1, which runs
    UnrealEditor-Cmd Cpp/SpaceGod.uproject -run=pythonscript -script=<abs>/tools/reflag_kit_cpu_access.py
Re-running is safe: a mesh that already has it is left alone.
"""

import unreal

ROOTS = ["/Game/ThirdParty/USC", "/Game/ThirdParty/SSC", "/Game/ThirdParty/StarSparrow"]

eal = unreal.EditorAssetLibrary
failures = []


def _log(msg):
    unreal.log(f"KitCpuAccess: {msg}")


def _fail(msg):
    failures.append(msg)
    unreal.log_error(f"KitCpuAccess: {msg}")


def reflag(root):
    """(meshes seen, meshes changed) under root."""
    if not eal.does_directory_exist(root):
        _log(f"{root}: not imported here, skipped")
        return 0, 0
    seen = changed = 0
    for path in eal.list_assets(root, recursive=True, include_folder=False):
        if str(eal.find_asset_data(path).asset_class_path.asset_name) != "StaticMesh":
            continue
        seen += 1
        try:
            mesh = eal.load_asset(path)
            if mesh.get_editor_property("allow_cpu_access"):
                continue
            mesh.set_editor_property("allow_cpu_access", True)
            if not eal.save_loaded_asset(mesh, only_if_is_dirty=False):
                _fail(f"{path}: not saved")
                continue
            changed += 1
        except Exception as error:  # keep going; the summary names every failure
            _fail(f"{path}: {error}")
    _log(f"{root}: {seen} meshes, {changed} set")
    return seen, changed


def main():
    seen = changed = 0
    for root in ROOTS:
        s, c = reflag(root)
        seen += s
        changed += c
    _log(f"SUMMARY meshes={seen} set={changed} failures={len(failures)}")
    for f in failures:
        unreal.log_error(f"KitCpuAccess: FAILURE {f}")


main()

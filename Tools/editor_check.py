"""Check the real editor viewport using -ExecutePythonScript, outside PIE."""
from pathlib import Path
import json
import unreal as u

editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
world = editor.get_editor_world()
if world.get_name() != "FirstIsland":
    raise RuntimeError(f"Unexpected map {world.get_name()}")
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
island = next(a for a in actors.get_all_level_actors() if isinstance(a, u.EdenIsland))
editor.set_level_viewport_camera_info(u.Vector(-50635.5, 50832, 1393.4), u.Rotator(roll=0, pitch=-21.55185, yaw=-60.1632))
elapsed = 0.0
captured = False


def tick(dt):
    global elapsed, captured
    elapsed += dt
    try:
        if elapsed > 7 and not captured:
            groups = island.get_components_by_class(u.InstancedStaticMeshComponent)
            meshes = island.get_components_by_class(u.ProceduralMeshComponent)
            source = json.loads((Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / "Local/Props.json").read_text())
            total = sum(g.get_instance_count() for g in groups)
            if total != len(source["trees"]) + len(source["instances"]) or len(meshes) != 2:
                raise RuntimeError(f"Unexpected groups: {len(groups)}, terrain/water: {len(meshes)}")
            filename = str(Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / "EditorView.png")
            u.AutomationLibrary.take_high_res_screenshot(1600, 900, filename)
            u.log("EDEN_EDITOR_READY")
            captured = True
        if elapsed < 15:
            return
    except Exception as error:
        u.log_error(str(error))
    u.unregister_slate_post_tick_callback(handle)
    u.EditorPythonScripting.set_keep_python_script_alive(False)


handle = u.register_slate_post_tick_callback(tick)
u.EditorPythonScripting.set_keep_python_script_alive(True)

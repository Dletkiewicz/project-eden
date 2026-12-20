"""Create the editor level, keeping imported data in transient components."""
import unreal as u

levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
path = "/Game/Generated/FirstIsland"
if u.EditorAssetLibrary.does_asset_exist(path):
    if not levels.load_level(path):
        raise RuntimeError("Cannot load FirstIsland")
else:
    if not levels.new_level(path):
        raise RuntimeError("Cannot create FirstIsland")
    actors.spawn_actor_from_class(u.EdenIsland, u.Vector(0, 0, 0))
    actors.spawn_actor_from_class(u.PlayerStart, u.Vector(-30000, -45000, 23000))
    if not levels.save_current_level():
        raise RuntimeError("Cannot save FirstIsland")
if not any(isinstance(a, u.EdenIsland) for a in actors.get_all_level_actors()):
    raise RuntimeError("Missing island actor")
u.log("EDEN_LEVEL_READY")

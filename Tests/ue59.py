"""Portable integration contracts for the Windows launcher and editor commandlet."""
import configparser
import json
from pathlib import Path
import re
import runpy
import sys
from types import SimpleNamespace
from unittest.mock import MagicMock, patch

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "Tools/Hotel"))
from route import FINISH

project = json.loads((root / "StealTheNoise.uproject").read_text())
assert project["EngineAssociation"] == "5.9"
plugins = {item["Name"] for item in project["Plugins"]
           if item["Enabled"] and item["TargetAllowList"] == ["Editor"]}
assert {"PythonScriptPlugin", "EditorScriptingUtilities"} <= plugins
for role in ("Game", "Editor", "Server", "Client"):
    suffix = "" if role == "Game" else role
    rules = (root / f"Source/StealTheNoise{suffix}.Target.cs").read_text()
    assert f"Type = TargetType.{role};" in rules
    assert "BuildSettingsVersion.Latest" in rules and "EngineIncludeOrderVersion.Latest" in rules
settings = configparser.ConfigParser()
settings.read(root / "Config/DefaultEditorPerProjectUserSettings.ini")
pie = settings["/Script/UnrealEd.LevelEditorPlaySettings"]
assert pie["PlayNetMode"] == "PIE_ListenServer" and pie.getint("PlayNumberOfClients") == 2
assert pie.getboolean("CreateAudioDeviceForEveryPlayer")
launcher = (root / "Playtest.cmd").read_text()
assert "MinorVersion -ne 9" in launcher and "MajorVersion -ne 5" in launcher
assert "StealTheNoiseEditor Win64 Development" in launcher
assert "StealTheNoiseServer" not in launcher and "StealTheNoiseClient" not in launcher
assert launcher.index("-run=pythonscript") < launcher.index("STN_FINISHES_SAVED") < launcher.index('start ""')
assert set(re.search(r"for %%M in \(([^)]+)\)", launcher).group(1).split()) == set(FINISH)
assert "Playtest.cmd" in (root / "Tools/BuildEditor.ps1").read_text()
assert "BuildEditor.ps1" in (root / "Tools/BuildDuels.ps1").read_text()


class Material:
    def __init__(self, name):
        self.name = name


# Exercise real generation control flow without claiming to compile shader code.
library = MagicMock()
library.add_custom_input.return_value = 1
assets = MagicMock()
saved = {}
assets.does_asset_exist.side_effect = lambda path: path in saved
assets.load_asset.side_effect = saved.get


def save(mat, only_if_dirty):
    assert not only_if_dirty
    saved["/Game/Hotel/Finishes/" + mat.name] = mat
    return True


assets.save_loaded_asset.side_effect = save
factory = MagicMock()
factory.create_asset.side_effect = lambda name, *args: Material(name)
ue = SimpleNamespace(MaterialEditingLibrary=library, Material=Material,
                     EditorAssetSubsystem=object, get_editor_subsystem=lambda cls: assets,
                     AssetToolsHelpers=SimpleNamespace(get_asset_tools=lambda: factory),
                     MaterialFactoryNew=object, LinearColor=lambda *values: values,
                     MaterialProperty=SimpleNamespace(MP_BASE_COLOR="color", MP_ROUGHNESS="rough",
                                                     MP_METALLIC="metal", MP_EMISSIVE_COLOR="light"),
                     MaterialUsage=SimpleNamespace(MATUSAGE_INSTANCED_STATIC_MESHES="instanced"),
                     CustomMaterialOutputType=SimpleNamespace(CMOT_FLOAT1=1), log=MagicMock())
for kind in ("Constant3Vector", "WorldPosition", "Custom", "Multiply", "Constant"):
    setattr(ue, "MaterialExpression" + kind, kind)
script = root / "Tools/Hotel/build_materials.py"
with patch.dict(sys.modules, {"unreal": ue}):
    for iteration in (1, 2):
        runpy.run_path(str(script))
        assert len(saved) == len(FINISH) == factory.create_asset.call_count == 11
        assert assets.save_loaded_asset.call_count == iteration * len(FINISH)
        assert library.set_material_usage.call_count == iteration * len(FINISH)
        assert library.connect_material_property.call_count == iteration * 34
        ue.log.assert_called_with("STN_FINISHES_SAVED=11")
    library.connect_material_expressions.return_value = False
    try:
        runpy.run_path(str(script))
    except RuntimeError as error:
        assert "Cannot connect" in str(error)
    else:
        raise AssertionError("Failed graph connection was ignored")
    assert ue.log.call_count == 2
print("PASS: UE 5.9 launcher contracts, four targets, PIE defaults and mocked material creation, regeneration and error propagation")

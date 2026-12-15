# Rebuild the prototype props
Run these commands **from this directory** with Python 3, NumPy and Pillow and Blender 4.3 or compatible on an approved workstation.

    python texture.py
    blender -b -noaudio --factory-startup -t 6 --python-exit-code 1 --python make_prop.py

The scripts write two self-contained glTF 2.0 meshes and a Cycles render here. The wood backing and lights are only in the render, not in the exports. Import the GLBs using the art handoff; no Unreal binary assets are generated or auto-committed. No network downloads or third-party models are needed to run the recipe after installing the tools.

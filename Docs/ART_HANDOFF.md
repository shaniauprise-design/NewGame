# Night Service Hotel: art handoff
The browser-verified GLBs are source art. The hall concept is a lighting/material reference, not modeled geometry. Neither GLB has been imported into this Unreal project.

| Source | Triangle count | Texture/material entries | Target Unreal name |
|---|---:|---:|---|
| `STN_Elevator_Call_Panel.glb` (13.8 × 29.6 cm face) | 7,736 | 3 embedded textures / 7 materials | `SM_Hotel_CallPanel_01` |
| `STN_Service_Keycard.glb` (85.6 × 54 mm) | 3,250 | 0 embedded textures / 4 materials | `SM_Hotel_Keycard_01` |

Retrieve the approved GLBs from the chat, or use the Blender source generators in `Tools/Art`. Import static meshes, materials and textures via [Epic’s glTF import workflow](https://dev.epicgames.com/documentation/en-us/unreal-engine/importing-gltf-files-into-unreal-engine) into `/Game/Hotel/Props`. Check the real-world size in centimeters, forward axis, metalness, roughness, normals and amber emissive in gameplay lighting. Attach the props as visual children of the existing stations; do not create another interaction or duplicate sound source. Keep collision simple.

Dress one stretch of corridor first: authentic lift surround, walnut wall bays, veined stone skirting, carpet threshold, warm sconce and a service door. Keep the call plate and the indicator readable in darkness. Next sign-off: asset import, both clients' placement, representative packaged performance, and stills captured in Unreal. Before committing binary maps or assets, confirm Git LFS setup and storage allowance. Browser screenshots are not Unreal sign-off.

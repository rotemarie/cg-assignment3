# Computer Graphics Assignment 3: AL

Rendering and moving AL, a character built from 35 mesh parts, with OpenGL in C++.
Based on the course's [BasicOpenGL](https://github.com/OfirGiladBGU/BasicOpenGL) engine (branch `mesh-loading`). The engine's original README is in [`ENGINE_README.md`](ENGINE_README.md).

Everything in the assignment is implemented, including both bonus features (`V` and `L`).

## How to run
```
make
cd bin
./main
```
Run it from inside `bin`, because the resources are loaded relative to it. The terminal prints the selected joint, the rotation angle, the active modes and the picked part.

## Controls

### Keyboard
| Key | Action |
|---|---|
| `H` | Select the head (neck joint) |
| `1` / `2` | Select the left / right shoulder |
| `3` / `4` | Select the left / right elbow |
| `5` / `6` | Select the left / right wrist |
| `7` / `8` | Select the left / right hip |
| `9` / `0` | Select the left / right knee |
| Up / Down | Rotate the joint around X (negative / positive angle) |
| Left / Right | Rotate the joint around Z (positive / negative angle) |
| `I` / `O` | Rotate the joint around Y (positive / negative angle) |
| `Z` / `A` | Rotation angle ÷2 (minimum 5) / ×2 (maximum 80). Starts at 10 |
| `W` | Local / world rotation axes |
| `P` | Picking Mode on / off |
| `R` | Reset |
| `V` | Bonus: Perspective / Orthographic projection |
| `L` | Bonus: rotation limits on / off |

Left and right are AL's own sides.

### Mouse
| Action | On AL (or on the background in Picking Mode) | On a body part in Picking Mode |
|---|---|---|
| Left drag | Rotate the whole AL around the global Y and X axes | Rotate the part around its own center |
| Right drag | Move the camera; AL follows the mouse | Move the part; it stays under the mouse |
| Scroll | Move the camera forward / backward | The same |

## Examples

| | |
|---|---|
| <img src="results/initial_view.png" width="380"><br>Initial view | <img src="results/mouse_rotation.png" width="380"><br>The whole AL rotated by the mouse |
| <img src="results/elbow_local_axes.png" width="380"><br>Left shoulder raised by 90°, then the elbow rotated by 60° around X: **local** axes | <img src="results/elbow_world_axes.png" width="380"><br>The same keys with **world** axes |
| <img src="results/joints_example.png" width="380"><br>The example from Part 4: shoulder 90°, elbow 90°, then the shoulder around Y. The arm stays attached | <img src="results/picking.png" width="380"><br>Picking Mode: the left arm was moved and rotated together with its children |
| <img src="results/orthographic.png" width="380"><br>Bonus: Orthographic projection | <img src="results/orthographic_near_slice.png" width="380"><br>Bonus: the near plane slices AL |

## Changes to the engine

### New files
| File | Contents |
|---|---|
| `src/AL.h/.cpp` | The Rig Table and the joint limits.<br>`BodyPart`: one part (mesh, parent, pivot, local rotation, picking matrix). `UpdateGlobalModel` computes its Model matrix, `ApplyPicking` moves it in world space, `IsWithinLimits` checks the limits.<br>`AL`: all the parts. `FindPart`, `UpdateModelMatrices`, `RotateJoint` (local and world axes), `ResetJoints`, `TranslatePicked`, `RotatePicked`, `ResetPicking`, `DrawIDs`, `FindPartByID`, `Draw` |
| `src/Scene.h` | `Scene`: everything the callbacks need (camera, AL, shader, selected joint, modes, picked part and its depth), with `Reset` and `ToggleProjection`. It is the Window User Pointer |
| `src/res/meshes/parts/*.ply` | AL's 35 parts |
| `results/*.png` | The example images above |

### Modified files
| File | Change |
|---|---|
| `src/Camera.h/.cpp` | **Projection:** new `SetPerspective`, `UpdateProjection`, `IsPerspective`, `SetSize`; `SetOrthographic` now uses the window's aspect ratio.<br>**View:** new `SetPosition`, `Reset`, `UpdateView`, `RotateScene`, `Pan`, `Zoom`.<br>**Picking:** new `DepthToDistance` (the Z-Buffer formula), `GetUnitsPerPixel`, `GetMouseTranslation`, `GetMouseRotation`, and the function `PickPart`.<br>**Callbacks:** implemented `KeyCallback`, `MouseButtonCallback`, `CursorPosCallback`, `ScrollCallback`; new `FramebufferSizeCallback`, so the window can be resized. `EnableInputs` no longer sets the Window User Pointer |
| `src/main.cpp` | Perspective camera at (0, −0.35, 10); creates `AL` and the `Scene`; each frame updates the Model matrices and draws AL. Removed `meshesScale` and the default shape |
| `src/res/shaders/basic.shader` | New uniform `u_PickingMode`: when it is 1, the color is only `u_Color` |
| `.gitignore` | Ignores `.DS_Store` and local notes |
| `README.md` | This file. The engine's README moved to `ENGINE_README.md` |

The other engine classes (`Mesh`, `Shader`, `Texture`, the buffers and `Debugger`) are unchanged.

## How it works

**Hierarchy.** Every frame, parents before children:

`M_global(part) = M_global(parent) × M_picking × T(pivot) × R_local × T(−pivot)`

**Joint rotations.**
- Local axes: `R_local = R_local × R_step`
- World axes: `R_local = R_parent⁻¹ × R_step × R_parent × R_local`

**Mouse.** Rotating, moving and zooming the whole AL change only the View matrix.

**Color picking.** On a click, every part is drawn to the back buffer with its index as a flat color, and `glReadPixels` reads the color and the depth under the mouse. The depth is converted to a distance from the camera:

`distance = near·far / (far − depth·(far − near))`

This gives the size of one pixel in world units at the clicked point, so the part stays under the mouse. This pass doesn't use `Mesh::Draw()`, because its polygon offset (made for the wireframe) changes the depth.

## Bonus

### `V`: Orthographic projection
AL has the same size as in the first perspective view, and moving the camera doesn't change it. Scrolling moves the near or the far plane through AL and slices him. The camera stops when the plane reaches his center.

### `L`: rotation limits
Minimum and maximum total angle, in degrees, that the keys can rotate each joint around each axis:

| Joint | X | Y | Z |
|---|---|---|---|
| Neck | −30…30 | −70…70 | −25…25 |
| Left shoulder | −90…40 | −30…30 | −20…90 |
| Right shoulder | −90…40 | −30…30 | −90…20 |
| Left elbow | −100…0 | −30…45 | −10…30 |
| Right elbow | −100…0 | −45…30 | −30…10 |
| Wrists | −60…60 | −40…40 | −30…30 |
| Left hip | −60…40 | −20…20 | −5…35 |
| Right hip | −60…40 | −20…20 | −35…5 |
| Knees | 0…110 | −10…10 | −5…5 |

- A rotation that would pass a limit is ignored.
- If a joint is already past a limit when the limits are turned on, it stays there and can only rotate back.
- The limits are separate for each joint, so extreme poses of several joints together can still make parts touch.

## Notes
- Before a joint is selected, the rotation keys do nothing.
- `R` resets the joints, the picked parts, the camera and AL's rotation, and also the selected joint, the rotation angle, the axes mode, the projection and the limits. The Picking Mode stays on if it was on.
- The world axes are AL's axes before the View matrix, so they turn on the screen together with him when he is rotated by the mouse.

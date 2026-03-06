# AnimationMCPReader

C++ Unreal Engine editor plugin that exposes animation asset internals as JSON for AI tooling via Python scripting.

Gives AI assistants deep access to animation data that Python can't reach natively — montage sections, blend space samples, ABP state machines, transitions, blend nodes, notify editing, bone tracks, virtual bones, skeleton info, and skeletal mesh info — through `UFUNCTION`s callable from the editor's Python environment.

## Why?

Animation data in Unreal is deeply nested across many asset types, and most of the interesting structure (montage section ordering, blend space sample positions, ABP state machine graphs, bone track keys) is only accessible through C++ APIs with no Python bindings. This plugin bridges that gap by serializing the data to JSON strings.

**Companion MCP server:** [unreal-animation-mcp](https://github.com/tumourlove/unreal-animation-mcp) wraps these functions as MCP tools for AI assistants (62 tools total).

**Complements** (does not replace):
- [unreal-source-mcp](https://github.com/tumourlove/unreal-source-mcp) — Engine-level source intelligence (full UE C++ and HLSL)
- [unreal-project-mcp](https://github.com/tumourlove/unreal-project-mcp) — Project-level source intelligence (your C++ code)
- [unreal-editor-mcp](https://github.com/tumourlove/unreal-editor-mcp) — Build diagnostics and editor log tools (Live Coding, error parsing, log search)
- [unreal-blueprint-mcp](https://github.com/tumourlove/unreal-blueprint-mcp) — Blueprint graph reading (nodes, pins, connections, execution flow)
- [unreal-blueprint-reader](https://github.com/tumourlove/unreal-blueprint-reader) — C++ editor plugin that serializes Blueprint graphs to JSON for AI tooling
- [unreal-material-mcp](https://github.com/tumourlove/unreal-material-mcp) — Material graph intelligence, editing, and procedural creation (46 tools: expressions, parameters, instances, graph building, templates, C++ plugin)
- [unreal-config-mcp](https://github.com/tumourlove/unreal-config-mcp) — Config/INI intelligence (resolve inheritance chains, search settings, diff from defaults, explain CVars)
- [unreal-niagara-mcp](https://github.com/tumourlove/unreal-niagara-mcp) — Niagara VFX intelligence and editing (emitters, modules, HLSL generation, procedural creation, 70 tools)
- [unreal-api-mcp](https://github.com/nicobailon/unreal-api-mcp) by [Nico Bailon](https://github.com/nicobailon) — API surface lookup (signatures, #include paths, deprecation warnings)

Together these servers give AI agents full-stack UE understanding: engine internals, API surface, your project code, build/runtime feedback, Blueprint graph data, config/INI intelligence, material graph inspection + editing, animation data inspection + editing, and Niagara VFX inspection + creation.

## Installation

Copy or symlink this plugin to your project's `Plugins/` folder:

```
MyProject/
  Plugins/
    AnimationMCPReader/
      AnimationMCPReader.uplugin
      Source/
        AnimationMCPReader/
          ...
```

Recompile the project or restart the editor.

## Prerequisites

- **Unreal Engine 5.x** (tested on 5.7)
- **Python Remote Execution** enabled in Project Settings (for AI tooling access)

## Python-Callable Functions (23)

All functions are static methods on `UAnimationMCPReaderLibrary`. All return JSON strings.

### Montage Editing (4)

| Function | Description |
|----------|-------------|
| `AddMontageSection(asset_path, section_name, start_time)` | Add a section to a montage at a given time |
| `DeleteMontageSection(asset_path, section_index)` | Delete a montage section by index |
| `SetSectionNext(asset_path, section_name, next_section_name)` | Set the next section link for a montage section |
| `SetSectionTime(asset_path, section_name, new_time)` | Set the start time of a montage section |

### BlendSpace Editing (3)

| Function | Description |
|----------|-------------|
| `AddBlendSpaceSample(asset_path, anim_path, x, y)` | Add a sample point to a blend space |
| `EditBlendSpaceSample(asset_path, sample_index, x, y, anim_path)` | Edit an existing blend space sample |
| `DeleteBlendSpaceSample(asset_path, sample_index)` | Delete a blend space sample by index |

### ABP Graph Reading (7)

| Function | Description |
|----------|-------------|
| `GetStateMachines(asset_path)` | Get all state machines with states, transitions, and entry state |
| `GetStateInfo(asset_path, machine_name, state_name)` | Get inner graph nodes for a specific state |
| `GetTransitions(asset_path, machine_name)` | Get detailed transitions with rule nodes |
| `GetBlendNodes(asset_path, graph_name)` | Get blend nodes with connected pins |
| `GetLinkedLayers(asset_path)` | Get linked animation layers |
| `GetGraphs(asset_path)` | Get all animation graphs with node/state machine counts |
| `GetNodes(asset_path, node_class_filter)` | Enumerate anim graph nodes, optional class filter |

### Notify Editing (2)

| Function | Description |
|----------|-------------|
| `SetNotifyTime(asset_path, notify_index, new_time)` | Set a notify's trigger time |
| `SetNotifyDuration(asset_path, notify_index, new_duration)` | Set a notify state's duration |

### Virtual Bones (2)

| Function | Description |
|----------|-------------|
| `AddVirtualBone(asset_path, source_bone, target_bone)` | Add a virtual bone between two bones |
| `RemoveVirtualBones(asset_path, bone_names)` | Remove virtual bones by name (empty array removes all) |

### Skeleton & Mesh Info (2)

| Function | Description |
|----------|-------------|
| `GetSkeletonInfo(asset_path)` | Full bone hierarchy, virtual bones, and bone count |
| `GetSkeletalMeshInfo(asset_path)` | Morph targets, sockets, LODs, materials, skeleton ref |

### Bone Tracks (3)

| Function | Description |
|----------|-------------|
| `AddBoneTrack(asset_path, bone_name)` | Add a bone track to an animation sequence |
| `RemoveBoneTrack(asset_path, bone_name, include_children)` | Remove a bone track (optionally with children) |
| `SetBoneTrackKeys(asset_path, bone_name, positions_json, rotations_json, scales_json)` | Set bone track keyframes from JSON arrays |

### Example (editor Python console)

```python
import unreal
result = unreal.AnimationMCPReaderLibrary.get_state_machines('/Game/Characters/ABP_Hero')
print(result)
```

## License

MIT

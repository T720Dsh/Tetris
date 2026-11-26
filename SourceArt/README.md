# Original ceramic PBR source candidate

Generator creates three128×128 RGB PNGs: BaseColor(sRGB), Normal(linear tangent +Y), ORM(linear R=unoccluded AO255,G=roughness,B=metallic0). Original mathematical periodic synthesis, no scraped textures/models, external samples or purchases. Copyright/provenance: generated for this project by the coding assistant in this session; project owner must set distribution terms before publication, no external CC0 claim.

```powershell
D:/Python/Python313/python.exe -B SourceArt/test_ceramic.py
D:/Python/Python313/python.exe -B SourceArt/generate_ceramic.py Saved/ArtCandidates/Ceramic-v1
```

Output directory must not already exist. Three unit tests pass: deterministic maps/channel bounds, PNG dimensions/CRC/decompression, refuse overwrite. Source scripts are committed; generated PNGs/manifest stay in ignored Saved, not Content. UE commandlet import now produced three texture assets and M_CeramicCandidate under ignored Content/ArtCandidates/CeramicV1; nothing enabled in default scene. Use import_ceramic.py once (refuses overwrite), verify_ceramic.py for read-only verification, with temporary -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities. No persistent plugin config was changed.

UE integration pending: import BaseColor sRGB on, Normal compression and green orientation verified against the actual tangent handedness, ORM sRGB off with separate channels; multiply albedo by piece tint. Generate static-mesh LODs and compare all skins/themes before default enable. Visual quality, tiling seam perceptibility, mip behavior and lit material response are NOT verified by numerical tests. Do not advertise this candidate as final art.

# FSC Żuk vendor source provenance
- Asset: (FREE) Żuk 3D model by Lionsharp Studios / Karol Miklas, originally published 27 Apr 2013.
- Original source: https://sketchfab.com/3d-models/free-zuk-3d-model-bb4OJb5V4L0hgYjM3vtGvPB7ZMt
- Author project: https://lionsharp.artstation.com/projects/oARvk ; https://www.behance.net/gallery/8375603/FSC-Zuk
- Original license: Creative Commons Attribution 4.0 International, https://creativecommons.org/licenses/by/4.0/. Attribution and indication of modifications required. CC license does not convey trademark rights.
- Attributed public redistributor: https://thuviensis.vn/file/xe-tai-nho-zuk-model-3d/ . Their license wrapper describes the library's non-commercial educational redistribution; the upstream artist grant is CC BY 4.0.
- Retrieved 2026-12-29, original wrapper archive SHA256 2BB57ACFC5801871C40FB3103F97755D1F3250EDB7E7D4C10E67EE8DA046981C.
- `lionsharp_zuk_original.zip`, `sketchfab_source.zip`, `original/` and `LICENSE.txt` preserve the acquired source and attribution unchanged.
- Derivative preparation script `prepare_zuk_wheels.py`: separates existing tire and rim mesh islands, aligns the original vehicle to the game's wheelbase and axes, places wheel pivots at their authentic centers, and preserves original UVs and packed atlas. Exterior intentionally stays closed pending door/interior work. No Unreal import.
- Proposed game attribution: “(FREE) Żuk 3D model” by Karol Miklas / Lionsharp Studios (Sketchfab), CC BY 4.0; modified for Build the Eiffel (rescaling, wheel separation, door/interior work, material/logo adaptation as applicable).

- Derivative v2: `prepare_zuk_doors.py`, `zuk_functional_prepared_v2.blend`, `fbx_v2`; actual front-door and top hinge separation with original UVs, thickness/seal geometry, custom cab/cargo deck/hitch enclosure, vehicle-pivot alignment, small trademark-removal material UV adaptations (`Werkzeug/zuk_import.py`).
- Derivative v3: `prepare_zuk_enclosure_v3.py`, `zuk_functional_prepared_v3.blend`, `fbx_v3/SM_Zuk_Interior.fbx`, `SM_Zuk_Complete.fbx`: fitted reverse-facing roof and side metal liners using original outer-shell faceting and UVs, rear lower cargo-valance closure. Exterior geometry and original source unchanged. Native mesh QA verifies 24 inward roof rays, 20 lower rear closure rays and 15 clear cargo-entry rays, 15 floor rays, wheel and open-door clearance.

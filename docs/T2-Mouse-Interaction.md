# Mouse/UI interaction alignment

User confirmed Classroom direction B (class relationships) and requested UI/character/scene art and easier exit/mouse controls. This Tetris milestone separates left-click UI from right-drag gameplay camera orbit, corrects swapped horizontal/vertical axes, disables orbit/zoom outside active gameplay or when unfocused, and removes frame-delta multiplication from wheel zoom. Production help/README updated. No external art imported. Asset preference question timed out; no permission inferred.

World test verifies horizontal yaw-only, vertical pitch-only and pitch bounds using actual BoardActor camera update. T2_mouse_orbit_build.log succeeded; T2_mouse_orbit_tests.log:56 Success, exit0. Physical mouse/visual usability remains unverified. Exit/pause button UX is next; not fixed by this camera patch.

# E.1: Bank explorer

The bank explorer shows the content of the project's banks in the editor and lets sound designers audition events.

The GDExtension explorer opens from the editor toolbar; the module explorer is a main-screen tab alongside Godot's 2D and 3D workspaces. Both read the banks found in the banks folder (A.2.5): their events, buses, VCAs and parameters, with paths and GUIDs. Sound designers and game developers find what FMOD Studio built without leaving Godot, and hear an event before placing it.

## Capabilities
- **E.1.1**: Game developers open the bank explorer from the editor toolbar in GDExtension projects or the main-screen tab in module builds, and browse the project's events, buses, VCAs and banks with their paths and GUIDs.
- **E.1.2**: Sound designers play and stop an event from the bank explorer, with or without fade out, and change its parameters while it plays.
- **E.1.3**: The bank explorer reloads the banks on demand, so that banks rebuilt in FMOD Studio show without restarting the editor.

## Rules
- **E.1.R1**: The bank explorer warns, naming the expected path, when the master banks are missing from the banks folder.

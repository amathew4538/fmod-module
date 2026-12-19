# Constitution

Global rules of FMOD's Godot integration. No spec may contradict an article. An implementation that does not yet satisfy an article breaks it, and the closest capability is `partial` with a tracker note naming the article. Articles have no priority order; when two pull in different directions, the maintainer decides. Adding, changing or deleting an article needs the maintainer's approval. Format: specs/FORMAT.md.

## §1: Godot integration has two supported forms
- FMOD integrates with Godot either as a GDExtension addon on an official, unmodified Godot build, or as a built-in module in a custom Godot build.
  - Why: Developers can choose a ready-to-install addon or integrate FMOD directly into their custom engine.

## §2: Godot comes first
- FMOD is offered through the concepts a Godot user already knows: nodes, resources, signals, properties, Project Settings, `res://` paths, editor tooling and the built-in class reference, under Godot's naming conventions.
  - Why: FMOD is used to make Godot games, so Godot's habits and workflows must keep applying; FMOD's own concepts (events, banks, buses, parameters) keep their FMOD names so FMOD Studio and its documentation stay recognisable.

## §3: The same game everywhere
- A game has the same audio features in the editor, in a debug export and in a release export, on every supported platform.
  - Except: debugging aids (live update, profiling, verbose FMOD logging); a mechanism imposed by a platform, such as static FMOD plugins on iOS; a feature FMOD's runtime does not offer on a platform, such as FMOD plugins on the web.
  - Why: What a sound designer hears while developing must be what players hear once the game ships, wherever it ships.

## §4: FMOD owns its native integration
- FMOD's addon and module provide the native runtime and platform integration; game developers use FMOD through Godot's API rather than managing FMOD's native libraries themselves.
  - Except: developers choosing the module build compile Godot with its matching FMOD SDK, and users supply libraries for third-party FMOD plugins.
  - Why: Native FMOD details stay behind the Godot API, while the module remains an intentional option for custom engine builds.

## §5: Every Godot language is served
- Every capability is reachable from every Godot scripting language through the same API registered with Godot; editor tooling may use GDScript or native Godot editor interfaces.
  - Why: C# and other GDExtension languages are first-class Godot languages, and their users choose FMOD for the same reasons.

## §6: The API follows Godot's stability
- FMOD's public Godot API (classes, methods, signals, node properties and Project Settings names) changes incompatibly only in a major version or when a Godot or FMOD change forces it.
  - Why: Outside major versions, upgrading FMOD must never cost more than upgrading Godot itself.

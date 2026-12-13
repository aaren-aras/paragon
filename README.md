![README Banner](banner.png)

### Prerequisites
This project uses **[Godot](https://godotengine.org/)** and **[GDExtension](https://docs.godotengine.org/en/4.4/tutorials/scripting/gdextension/what_is_gdextension.html)** 
to compile `.cpp` files into a `.dll` for the former to load at runtime, so the entire engine isn't being recompiled every time a change is made.

Every `.cpp` file in `native/src/` gets compiled individually into its own `.windows.template_debug.x86_64.obj` binary chunk. 
The linker then stitches all those `.obj` files together into the final `.dll` that Godot loads at runtime.

### Setup
Run `scons platform=windows target=template-debug` from `native/` to build the project.

### Retrospective
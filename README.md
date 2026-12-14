# ImCore

Shared Dear ImGui UI layer for the HH-Machinery applications (MTCAD, OpenStage).
Everything that is not specific to one application lives here and is maintained once.

## Contents

| Header (`imcore/…`)          | What it provides |
| ---------------------------- | ---------------- |
| `application.h`              | `imcore::Application`: SDL window, Vulkan, ImGui backends, per-frame begin/end, frame limiter, fatal-error dialog; `DrawMainDockspace` |
| `high_performance_gpu.h`     | `IMCORE_PREFER_HIGH_PERFORMANCE_GPU()` macro for the executable's `main.cpp` |
| `vulkan_runtime.h`           | Vulkan instance/device/swapchain setup, frame render/present, vsync handling (`imcore::runtime`) |
| `navbar.h`                   | Main navbar with two layouts: classic menus, or compact (optionally icon) buttons (`imcore::Navbar`) |
| `theme_manager.h`            | Theme loading and `apply_imgui_theme` |
| `icon_manager.h`             | Icon texture loading, theme recoloring or draw-time tinting |
| `shortcut_manager.h`         | Shortcut chords, storage strings and the assignment widget |
| `about_window.h`             | About window; the application supplies the version lines |
| `workspace_browser_window.h` | Workspace folder browser |
| `window_icon.h`              | Sets the SDL window icon from a PNG |
| `window_registry.h`          | Window registry: generates the "show windows" menu, "Close All" and runs per-frame window renderers (`imcore::WindowRegistry`) |
| `workspace_hosts.h`          | Extra application windows that each own a dockspace and OS window (`imcore::WorkspaceHostManager`) |
| `window_mode.h`              | Windowed / borderless / fullscreen helpers for SDL windows |

## Using it from an application

ImCore is a CMake library. Add it as a submodule (`first_party/ImCore`) and give it the pieces it
builds against before adding the subdirectory:

```cmake
set(IMCORE_IMGUI_DIR   ${CMAKE_SOURCE_DIR}/third_party/imgui)   # ImGui docking branch
set(IMCORE_STB_DIR     ${CMAKE_SOURCE_DIR}/third_party/stb)     # contains stb_image.h
set(IMCORE_SDL3_TARGET SDL3::SDL3)                              # whichever SDL3 target the app builds
add_subdirectory(first_party/ImCore ${CMAKE_BINARY_DIR}/imcore)

target_link_libraries(my_app PRIVATE imcore)
```

`imcore` links `imcore_imgui` (ImGui core + SDL3/Vulkan backends) publicly, so applications only add
ImGui extras of their own (ImPlot, ImGuizmo, …).

ImCore must never depend on an application. Differences between applications are configuration:

- `imcore::NavbarStyle` - `Layout::Menus` (text menus) or `Layout::Buttons` (+ `use_icons`).
- `set_icon_color_mode(IconColorMode)` - bake the theme color into icon textures or tint at draw time.
- `SetShortcutOptions(ShortcutOptions)` - shortcut matching mode and assignment widget style.
- `imcore::runtime::VulkanAppInfo`, `SetVSyncEnabled`.
- `AboutWindow::SetVersionLines`.

## Application

```cpp
imcore::AppConfig config;
config.title = "MyApp";
config.sdl_init_flags = SDL_INIT_GAMEPAD;
config.imgui_ini_path = settings_dir / "imgui.ini";
config.enable_viewports = true;                              // optional
config.on_imgui_context_created = [] { /* ImPlot, theme, ... */ };
config.on_quit_requested = [] { /* stop hardware, ... */ };

imcore::Application app;
if (!app.Init(config)) return 1;                             // shows an error dialog itself

while (app.BeginFrame()) {                                   // events, minimize, swapchain, NewFrame
    imcore::DrawMainDockspace("MyApp Workspace", "MyApp_Dockspace");
    // navbar, windows ...
    app.EndFrame(target_fps);                                // render, present, viewports, limiter
}

app.WaitIdle();
// destroy GPU resources created with app.LoadIconTexture(...)
app.Shutdown();
```

## Window registry

```cpp
imcore::WindowRegistry windows;
windows.AddRenderer([&](const ImGuiIO& io) { viewport.Render(io); });    // per-frame, in this order

windows.AddWindow("General", "", "Workspace Browser", browser);          // section, submenu, label, window
windows.AddWindow("Modeling windows", "Modeling Panels", "Viewport", viewport);
windows.AddCloseAllAction("Helper windows/tools", "Close All Panels");
windows.SetCloseAllHook([&] { /* state the registry does not know about */ });

// inside navbar.BeginDropdown(...):
windows.DrawMenuContents();
// every frame:
windows.RenderAll(io);
```

## Workspace host windows

Extra application windows with their own dockspace, each backed by its own OS window, so a
workspace can be spread over several monitors. Needs `ImGuiConfigFlags_DockingEnable` and
`ImGuiConfigFlags_ViewportsEnable`.

```cpp
imcore::WorkspaceHostOptions options;
options.dockspace_prefix = "MyApp_Workspace_Dockspace_";   // ImGui stores dock layouts under this name
imcore::WorkspaceHostManager hosts(options);
hosts.Load(settings.workspace_window_states, settings.workspace_window_ids);

// menu entry:  if (ImGui::MenuItem("New Workspace Window")) hosts.AddHost(vp->WorkPos, vp->WorkSize);
// every frame, after the navbar:
if (hosts.Render(vp->WorkPos, vp->WorkSize)) {
    settings.workspace_window_states = hosts.StatesText();
    settings.workspace_window_ids = hosts.IdsText();
    save(settings);
}
// optional frame limiter hint: hosts.AnyHostNeedsHighFps()
```

## Navbar

The navbar is immediate mode. The application describes its entries every frame and the style
decides how they are drawn:

```cpp
imcore::Navbar navbar;
imcore::NavbarStyle style;                       // Menus layout, like a classic ImGui menu bar
style.layout = imcore::NavbarStyle::Layout::Buttons;
style.use_icons = true;

if (navbar.Begin(style)) {
    if (navbar.BeginDropdown({.id = "file", .label = "File", .icon = file_icon})) {
        if (ImGui::MenuItem("New")) { /* ... */ }
        navbar.EndDropdown();
    }
    // Right-aligned entries are stacked from the right edge, so submit the rightmost first.
    if (navbar.Button({.id = "settings", .label = "Cfg", .tooltip = "Settings", .icon = cfg_icon, .align_right = true})) { /* ... */ }
    navbar.End();
}
```
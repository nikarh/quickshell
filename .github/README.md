# Quickshell, with my patches

This is [Quickshell](https://quickshell.org), the toolkit for desktop shells in QtQuick, with what I need for my desktop
on [sway](https://github.com/nikarh/sway). Everything about Quickshell itself is in [its README](../README.md) and
[its documentation](https://quickshell.org/docs/). Please don't report problems with this fork upstream.

It's based on the latest Quickshell **release**, now 0.3.2, not on upstream's `master`. The official repository is
[git.outfoxxed.me/quickshell/quickshell](https://git.outfoxxed.me/quickshell/quickshell), this fork is of its GitHub
mirror.

| Feature | In short |
|---|---|
| [Window capture on sway](#window-capture-on-sway) | `ScreencopyView` shows a window, live or once, through standard protocols |
| [Captures that don't crash](#captures-that-dont-crash) | resizing a captured window doesn't end Quickshell |

On Arch it's `quickshell-nikarh-git` in [my pacman repository](https://github.com/nikarh/arch-repo).

## Window capture on sway

**Why:** a picker for shared windows should show what is in them. Upstream captures a window only through a protocol of
Hyprland ([#160](https://github.com/quickshell-mirror/quickshell/issues/160)). Sway has the standard ones:
`ext-foreign-toplevel-list-v1` lists the windows, `ext-image-copy-capture-v1` captures them, as it already does for
screens.

![Windows captured live and once, and one found by its identifier](https://raw.githubusercontent.com/nikarh/quickshell/media/window-capture.png)

```qml
import Quickshell.Wayland

Repeater {
    model: ForeignToplevelList.toplevels
    ScreencopyView {
        required property ForeignToplevel modelData
        captureSource: modelData   // .identifier, .appId, .title
        live: true                 // a frame each time the window changes, or one with false
        constraintSize: Qt.size(320, 180)
    }
}

// The window xdg-desktop-portal-wlr's picker names as "Window: <title> (<identifier>)"
ScreencopyView { captureSource: ForeignToplevelList.byIdentifier(identifier) }
```

- `ForeignToplevelList` binds the protocol the first time it's used. The windows that exist come shortly after, so a
  binding that should follow them uses `ForeignToplevelList.toplevels.values.find(t => t.identifier === id)`.
- A live capture gets a frame only when the window changes, also on a workspace that isn't shown.
- A window that is closed while it's captured: the `ForeignToplevel` is destroyed, the view becomes empty.
- Windows hidden from captures (`deny capture` in [my sway](https://github.com/nikarh/sway#hidden-windows)) are black,
  as in every capture.
- Without the protocols, a warning says which one is missing, and the list stays empty.

**What it doesn't do:** a `ForeignToplevel` is not a `Toplevel` of `ToplevelManager`, which comes from
`wlr-foreign-toplevel-management`. No protocol says which of those is which window, and matching them by title or order
would be a guess, so they are two separate lists. A `ForeignToplevel` can't be activated, moved or closed.

## Captures that don't crash

**Why:** a frame fails when the captured window changed its size after Quickshell attached the buffer. Upstream ends
the whole process then, with `qFatal`. For a screen that's rare, for a window it's every resize.

The frame is captured again with the new size. Also:

- after a failure the frame is destroyed, so the capture doesn't get stuck;
- the capture source is destroyed once the session exists, it used to stay until the end;
- `ScreencopyView.stopped` is emitted when the compositor ends the stream, and `captureSourceChanged` when the source
  goes away. Both were documented, and never emitted.

## How this fork is kept

There's a branch for each Quickshell release, `nikarh/0.3.2` now. It starts at upstream's tag, then one commit for each
change. A new release gets a new branch, and the old ones stay:

```sh
git fetch --tags upstream
git switch -c nikarh/0.3.3 nikarh/0.3.2
git rebase --onto v0.3.3 v0.3.2
```

To build it, follow [upstream's instructions](../BUILD.md).

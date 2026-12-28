# UI, Main Menu & Camera Transition Guardrails

- **No Gameplay HUD on Main Menu:** Never render in-game HUD chrome (top bar, minimap, sidebar, objectives, or unit cards) while the Main Menu or loading transition is active.
- **No Fake Smooth Transitions:** Never describe a camera transition as "smooth" unless the code actually interpolates position and rotation over time (e.g., `FMath::InterpEaseInOut` / `FInterpTo`) from the exact previous transform to the target transform.
- **Fullscreen Launch & Visual Proof:** Always keep game launchers in native fullscreen (`-fullscreen -ResX=2560 -ResY=1440`, no `-windowed` or `-log` fallback) and capture/inspect the live screen before claiming a UI or camera flow is working.

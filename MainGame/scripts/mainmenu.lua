-- Scene script for assets/scenes/main_menu.xml (Game Mode 1: Main Menu)
-- Lifecycle hooks (isolated per-scene Lua environment):
--   onEnter()      - called once after scene actors are spawned
--   onUpdate(dt)   - called every frame while unpaused
--   onExit()       - called when transitioning to another scene or shutting down

function onEnter()
    Engine:SetGameMode(1)
    Engine:Log("Main Menu entered (Mode 1). Press Enter or Space to start Gameplay, Escape to quit.")
end

function onUpdate(dt)
    if Input.IsKeyPressed("Return") or Input.IsKeyPressed("Space") then
        Engine:LoadScene("gameplay")
    elseif Input.IsKeyPressed("Escape") then
        Engine:SetGameMode(0)
    end
end

function onExit()
    Engine:Log("Main Menu exited.")
end
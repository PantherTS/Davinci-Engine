-- Scene script for assets/scenes/gameplay.xml (Game Mode 2: Gameplay)
-- Lifecycle hooks (isolated per-scene Lua environment):
--   onEnter()      - called once after scene actors are spawned
--   onUpdate(dt)   - called every frame while unpaused
--   onExit()       - called when transitioning to another scene or shutting down

function onEnter()
    Engine:SetGameMode(2)
    Engine:Log("Gameplay started (Mode 2). Press Escape to return to Main Menu, F5 to save scene.")

    local player = Engine:GetPlayer()
    if player ~= nil then
        Engine:Log("Player ready: " .. player:GetName())
        -- Example shader / blend customization from Lua:
        -- player:SetShader("assets/shaders/textured_quad.vert", "assets/shaders/arcane_glow.frag")
        -- player:SetBlendMode("alpha")
    end
end

function onUpdate(dt)
    if Input.IsKeyPressed("Escape") then
        Engine:LoadScene("main_menu")
    elseif Input.IsKeyPressed("F5") then
        Engine:SaveScene("assets/scenes/saved_gameplay.xml")
    end
end

function onExit()
    Engine:Log("Gameplay exited.")
end


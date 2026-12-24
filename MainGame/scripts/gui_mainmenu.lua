-- Scene script for assets/scenes/main_menu.xml
-- Runs in its own isolated Lua environment with lifecycle hooks:
--   onEnter()      - called once after scene actors are spawned
--   onUpdate(dt)   - called every frame while unpaused
--   onExit()       - called when transitioning to another scene or shutting down

function onEnter()
    Engine:SetGameMode(2)
    Engine:Log("main_menu scene entered via Lua.")

    local player = Engine:GetPlayer()
    if player ~= nil then
        Engine:Log("Player ready: " .. player:GetName())
        -- Example shader / sprite customization from Lua:
        -- player:SetShader("assets/shaders/textured_quad.vert", "assets/shaders/textured_quad.frag")
        -- player:SetBlendMode("alpha")
    end
end

function onUpdate(dt)
    -- Scene-level logic runs every frame here.
    -- Example:
    -- if Input.IsKeyPressed("Escape") then
    --     Engine:SetGameMode(0)
    -- end
end

function onExit()
    Engine:Log("main_menu scene exited.")
end
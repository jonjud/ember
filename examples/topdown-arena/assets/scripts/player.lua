-- Attach this script to the Player Entity.
local MOVE_SPEED = 220.0

function OnCreate()
    log.info("Top-down Arena: Player ready")
end

function OnUpdate(delta_seconds)
    local x, y = entity.get_position()
    local dx, dy = 0.0, 0.0
    if input.is_down("MoveLeft") then dx = dx - 1.0 end
    if input.is_down("MoveRight") then dx = dx + 1.0 end
    if input.is_down("MoveUp") then dy = dy - 1.0 end
    if input.is_down("MoveDown") then dy = dy + 1.0 end

    local length_squared = dx * dx + dy * dy
    if length_squared > 0.0 then
        local inverse_length = 1.0 / math.sqrt(length_squared)
        dx, dy = dx * inverse_length, dy * inverse_length
        entity.set_position(x + dx * MOVE_SPEED * delta_seconds,
                            y + dy * MOVE_SPEED * delta_seconds)
    end
end

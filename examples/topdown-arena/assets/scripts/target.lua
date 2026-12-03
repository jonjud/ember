-- Attach this script to the Target Entity.
local QUERY_HALF_SIZE = 90.0

function OnCreate()
    log.info("Top-down Arena: Target query ready")
end

function OnUpdate(delta_seconds)
    local x, y = entity.get_position()
    local ids = physics.overlap_aabb(
        x - QUERY_HALF_SIZE, y - QUERY_HALF_SIZE,
        x + QUERY_HALF_SIZE, y + QUERY_HALF_SIZE
    )
    for index = 1, #ids do
        local other = scene.find_entity(ids[index])
        if other ~= nil and other.id ~= entity.id then
            log.info("Nearby Entity: " .. other.get_name())
        end
    end
end

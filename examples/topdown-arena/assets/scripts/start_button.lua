-- Optional: attach this script to the same Entity as a UI Button.
function OnCreate()
    log.info("Top-down Arena: Start button ready")
end

function OnUIButtonClicked()
    log.info("Start button clicked")
    if audio.is_playing() then audio.stop() else audio.play() end
end

# Mobile prototype
UE 5.6. Create a test map with floor collision, lighting and PlayerStart. Create a character Blueprint derived from BRCharacter and assign a licensed skeletal mesh and animation Blueprint. Use BRMobileController for touch UI: call MobileMove every frame while joystick is held; MobileLook on drag; MobileJump and MobileSprint on press/release; MobileCrouch on tap. No touch widgets or assets are included yet.
BRMatchState exposes replicated phase and alive count; authoritative match rules still need implementation. Test with two PIE clients before mobile packaging.

#include "pc_platform.h"
#include <aurora/pad.hpp>

using aurora::binding::Binding;
using aurora::binding::ControlId;
using aurora::binding::PhysicalInput;

static Binding key(SDL_Scancode scancode, ControlId target, float scale = 1.0f)
{
	return {.input = {.control = PhysicalInput::Key{scancode}}, .target = target, .scale = scale};
}

void doshin_init_input()
{
	PADInit();
	const auto& pad = aurora::pad::controls();
	aurora::pad::set_default_keyboard_bindings(0, {
		key(SDL_SCANCODE_RETURN, pad.start),
		key(SDL_SCANCODE_SPACE, pad.a),
		key(SDL_SCANCODE_BACKSPACE, pad.b),
		key(SDL_SCANCODE_J, pad.a),
		key(SDL_SCANCODE_K, pad.b),
		key(SDL_SCANCODE_L, pad.x),
		key(SDL_SCANCODE_I, pad.y),
		key(SDL_SCANCODE_U, pad.z),
		key(SDL_SCANCODE_Q, pad.l),
		key(SDL_SCANCODE_E, pad.r),
		key(SDL_SCANCODE_UP, pad.up),
		key(SDL_SCANCODE_DOWN, pad.down),
		key(SDL_SCANCODE_LEFT, pad.left),
		key(SDL_SCANCODE_RIGHT, pad.right),
		key(SDL_SCANCODE_T, pad.rightY),
		key(SDL_SCANCODE_G, pad.rightY, -1),
		key(SDL_SCANCODE_F, pad.rightX, -1),
		key(SDL_SCANCODE_H, pad.rightX),
		key(SDL_SCANCODE_W, pad.leftY),
		key(SDL_SCANCODE_S, pad.leftY, -1),
		key(SDL_SCANCODE_A, pad.leftX, -1),
		key(SDL_SCANCODE_D, pad.leftX),
	});
}

static bool resetPressed;

void doshin_read_pad(PADStatus* pads)
{
	PADRead(pads);
	doshin_script_pad(pads);
	constexpr u16 combo = PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_START;
	static bool held;
	bool pressed = (pads[0].button & combo) == combo;
	resetPressed = pressed && !held;
	held = pressed;
	if (pressed)
		pads[0].button &= ~combo;
}

bool doshin_reset_pressed() { return resetPressed; }

/*
 *  C64_ESP32.i - joysticki na ESP32 (zamiast SDL, wlaczane do C64.cpp)
 *
 *  Esp32s3_c64Frodo - Frodo 4.5 na ESP32-S3
 */

void C64::open_close_joystick(int port, int oldjoy, int newjoy)
{
	// ESP32: joysticki sa zawsze "podlaczone" (przyciski / WWW), nic do otwierania
}

void C64::open_close_joysticks(int oldjoy1, int oldjoy2, int newjoy1, int newjoy2)
{
	open_close_joystick(0, oldjoy1, newjoy1);
	open_close_joystick(1, oldjoy2, newjoy2);
}

void C64::JoystickAdded(int32_t index)
{
}

void C64::JoystickRemoved(int32_t instance_id)
{
}

uint8_t C64::poll_joystick(int port)
{
	return ESP32_PollJoystick(port);
}

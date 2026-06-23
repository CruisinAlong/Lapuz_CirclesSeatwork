#pragma once
#include "InputListener.h"
#include "Point.h"
#include <map>
class InputSystem
{
private:
	InputSystem() noexcept;
	~InputSystem() noexcept;
	InputSystem(const InputSystem&) = delete;
	InputSystem& operator=(const InputSystem&) = delete;

	static InputSystem* sharedInstance;



public:
	static InputSystem* getInstance();
	static void initialize();
	static void destroy();

	static InputSystem* get();

	bool init() { return true; }
	bool release() { return true; }

	void update();
	void addListener(InputListener* listener);
	void removeListener(InputListener* listener);
private:
	std::map<InputListener*, InputListener*> m_map_listeners;
	unsigned char m_key_states[256] = {};
	unsigned char m_old_key_states[256] = {};
	Point m_old_mouse_pos;
	bool m_first_time = true;
	bool m_left_button_down = false;
	bool m_right_button_down = false;
};
#include "InputSystem.h"
#include <Windows.h>
#include "Debug.h"

InputSystem* InputSystem::sharedInstance = nullptr;

InputSystem::InputSystem() noexcept
{
}

InputSystem::~InputSystem() noexcept
{
}

void InputSystem::update()
{
	POINT current_mouse_pos = {};
	::GetCursorPos(&current_mouse_pos);

	if (m_first_time) {
		m_old_mouse_pos = Point(current_mouse_pos.x, current_mouse_pos.y);
		m_first_time = false;
	}

	Point deltaPos(current_mouse_pos.x - m_old_mouse_pos.m_x, current_mouse_pos.y - m_old_mouse_pos.m_y);

	if (deltaPos.m_x != 0 || deltaPos.m_y != 0) {
		for (auto it = m_map_listeners.begin(); it != m_map_listeners.end(); ++it)
		{
			it->second->onMouseMove(deltaPos);
		}
	}

	SHORT leftState = ::GetAsyncKeyState(VK_LBUTTON);
	bool leftDownNow = (leftState & 0x8000) != 0;
	if (leftDownNow && !m_left_button_down) {
		for (auto it = m_map_listeners.begin(); it != m_map_listeners.end(); ++it)
		{
			it->second->onLeftMouseDown(deltaPos);
		}
	}
	else if (!leftDownNow && m_left_button_down) {
		for (auto it = m_map_listeners.begin(); it != m_map_listeners.end(); ++it)
		{
			it->second->onLeftMouseUp(deltaPos);
		}
	}
	m_left_button_down = leftDownNow;

	SHORT rightState = ::GetAsyncKeyState(VK_RBUTTON);
	bool rightDownNow = (rightState & 0x8000) != 0;
	if (rightDownNow && !m_right_button_down) {
		for (auto it = m_map_listeners.begin(); it != m_map_listeners.end(); ++it)
		{
			it->second->onRightMouseDown(deltaPos);
		}
	}
	else if (!rightDownNow && m_right_button_down) {
		for (auto it = m_map_listeners.begin(); it != m_map_listeners.end(); ++it)
		{
			it->second->onRightMouseUp(deltaPos);
		}
	}
	m_right_button_down = rightDownNow;

	m_old_mouse_pos = Point(current_mouse_pos.x, current_mouse_pos.y); 

	static unsigned long long lastSampleMs = 0;
	static size_t lastListenerCount = static_cast<size_t>(-1);
	static unsigned long long lastGetStateFailMs = 0;
	const unsigned long long now = ::GetTickCount64();

	bool ok = ::GetKeyboardState(m_key_states) != 0;

	if (!ok) {
		if (now - lastGetStateFailMs > 2000) {
			LOG("InputSystem::update - GetKeyboardState returned FALSE");
			lastGetStateFailMs = now;
		}
		return;
	}

	size_t listenerCount = m_map_listeners.size();
	if (listenerCount != lastListenerCount) {
		LOG("InputSystem::update - listeners=%zu", listenerCount);
		lastListenerCount = listenerCount;
	}

	if (now - lastSampleMs > 500) {
		char sample[16] = {};
		for (int i = 0; i < 16; ++i) sample[i] = static_cast<char>(m_key_states[i]);
		LOG("InputSystem::update - key bytes[0..15]=%02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X",
			(unsigned char)sample[0], (unsigned char)sample[1], (unsigned char)sample[2], (unsigned char)sample[3],
			(unsigned char)sample[4], (unsigned char)sample[5], (unsigned char)sample[6], (unsigned char)sample[7],
			(unsigned char)sample[8], (unsigned char)sample[9], (unsigned char)sample[10], (unsigned char)sample[11],
			(unsigned char)sample[12], (unsigned char)sample[13], (unsigned char)sample[14], (unsigned char)sample[15]);
		lastSampleMs = now;
	}

	for (unsigned int i = 0; i < 256; i++)
	{
		bool isDown = (m_key_states[i] & 0x80) != 0;
		bool wasDown = (m_old_key_states[i] & 0x80) != 0;

		if (isDown && !wasDown) {
			LOG("InputSystem::update - KeyDown detected: code=%u (0x%02X)", i, i);
			for (auto it = m_map_listeners.begin(); it != m_map_listeners.end(); ++it)
			{
				it->second->onKeyDown(i);
			}
		}
		else if (!isDown && wasDown) {
			LOG("InputSystem::update - KeyUp detected: code=%u (0x%02X)", i, i);
			for (auto it = m_map_listeners.begin(); it != m_map_listeners.end(); ++it)
			{
				it->second->onKeyUp(i);
			}
		}
	}

	::memcpy(m_old_key_states, m_key_states, sizeof(unsigned char) * 256);
}

void InputSystem::addListener(InputListener* listener)
{
	LOG("InputSystem::addListener - adding listener %p (count before=%zu)", listener, m_map_listeners.size());
	m_map_listeners.insert(std::make_pair<InputListener *, InputListener *>(std::forward<InputListener *>(listener), std::forward<InputListener*>(listener)));
	LOG("InputSystem::addListener - listener added %p (count after=%zu)", listener, m_map_listeners.size());
}

void InputSystem::removeListener(InputListener* listener)
{
	LOG("InputSystem::removeListener - removing listener %p (count before=%zu)", listener, m_map_listeners.size());
	std::map<InputListener*, InputListener*>::iterator it = m_map_listeners.find(listener);

	if (it != m_map_listeners.end())
	{
		m_map_listeners.erase(it);
	}
	LOG("InputSystem::removeListener - removed listener %p (count after=%zu)", listener, m_map_listeners.size());
}

InputSystem* InputSystem::getInstance()
{
	if (sharedInstance == nullptr)
	{
		sharedInstance = new InputSystem();
	}
	return sharedInstance;
}

InputSystem* InputSystem::get()
{
	return getInstance();
}
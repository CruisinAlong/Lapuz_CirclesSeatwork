#pragma once
#include "Window.h"
#include "GraphicsEngine.h"
#include "SwapChain.h"
#include "DeviceContext.h"
#include "VertexBuffer.h"
#include "ConstantBuffer.h"
#include "IndexBuffer.h"
#include "VertexShader.h"
#include "PixelShader.h"

#include "InputListener.h"
#include <vector>

class AppWindow : public Window, public InputListener
{
public:
	AppWindow();

	void updateQuadPosition();

	~AppWindow();

	void onCreate() override;
	void onUpdate() override;
	void onDestroy() override;


	void onFocus() override;
	void onKillFocus() override;


	void onKeyDown(int key) override;
	void onKeyUp(int key) override;

	void onLeftMouseDown(const Point& delta_mouse_pos) override;
	void onLeftMouseUp(const Point& delta_mouse_pos) override;
	void onRightMouseDown(const Point& delta_mouse_pos) override;
	void onRightMouseUp(const Point& delta_mouse_pos) override;
	void onMouseMove(const Point& delta_mouse_pos) override;

private:
	bool createGraphicsWindow();

private:
	SwapChain* m_swap_chain;
	VertexBuffer* m_vb;
	VertexShader* m_vs;
	PixelShader* m_ps;
	ConstantBuffer* m_cb;
	IndexBuffer* m_ib;
private:
	float m_old_delta;
	float m_new_delta;
	float m_delta_time;

	float m_delta_pos;
	float m_delta_scale;

	float m_rotation_x;
	float m_rotation_y;

	float m_rot_vel_x;
	float m_rot_vel_y;


	struct Circle {
		float x, y;     
		float vx, vy;   
		float radius;   
	};

	std::vector<Circle> m_circles;
};
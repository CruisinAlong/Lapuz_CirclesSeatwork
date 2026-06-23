#include <Windows.h>
#include <cstdarg>
#include <cstdio>
#include <cmath>
#include <random>
#include "Vector3D.h"
#include "Matrix4x4.h"
#include "InputSystem.h"
#include "Debug.h"
#include "AppWindow.h"

struct vertex
{
	Vector3D position;
	Vector3D color0;
	Vector3D color1;
};

__declspec(align(16))
struct constant
{
	Matrix4x4 m_world;
	Matrix4x4 m_view;
	Matrix4x4 m_projection;
	float m_time;
	float padding[3];

	float viewport_width;
	float viewport_height;
	float circle_x;
	float circle_y;
	float circle_radius;
};

static void DebugLogLocal(const char* format, ...)
{
	char buf[1024];
	va_list args;
	va_start(args, format);
	vsnprintf_s(buf, sizeof(buf), _TRUNCATE, format, args);
	va_end(args);
	OutputDebugStringA(buf);
	OutputDebugStringA("\n");
}

static void DebugLog(const char* format, ...)
{
	char buf[1024];
	va_list args;
	va_start(args, format);
	vsnprintf_s(buf, sizeof(buf), _TRUNCATE, format, args);
	va_end(args);
	OutputDebugStringA(buf);
	OutputDebugStringA("\n");
}

static bool s_logged_missing_resources = false;
static bool s_logged_render_started = false;

AppWindow::AppWindow()
	: m_swap_chain(nullptr),
	m_vb(nullptr),
	m_vs(nullptr),
	m_ps(nullptr),
	m_cb(nullptr),
	m_ib(nullptr),
	m_old_delta(0.0f),
	m_new_delta(0.0f),
	m_delta_time(0.0f),
	m_delta_pos(0.0f),
	m_delta_scale(0.0f),
	m_rotation_x(0.0f),
	m_rotation_y(0.0f),
	m_rot_vel_x(0.0f),
	m_rot_vel_y(0.0f),
	m_circles()
{
}

AppWindow::~AppWindow()
{
}

void AppWindow::updateQuadPosition()
{
	constant cc;
	{
		double ticks = static_cast<double>(::GetTickCount64());
		const double periodMs = 2000.0;
		double phase = std::fmod(ticks, periodMs) / periodMs;
		float t = (phase < 0.5) ? static_cast<float>(phase * 2.0) : static_cast<float>(2.0 - phase * 2.0);
		cc.m_time = t;
	}

	if (m_delta_time > 0.0f)
	{
		m_rotation_x += m_rot_vel_x * m_delta_time;
		m_rotation_y += m_rot_vel_y * m_delta_time;
	}

	RECT rc = this->getClientWindowRect();
	const float left = 0.0f;
	const float top = 0.0f;
	const float right = static_cast<float>(rc.right - rc.left);
	const float bottom = static_cast<float>(rc.bottom - rc.top);

	for (auto &c : m_circles)
	{
		c.x += c.vx * m_delta_time;
		c.y += c.vy * m_delta_time;

		if (c.x - c.radius < left)
		{
			c.x = left + c.radius;
			c.vx = fabsf(c.vx);
		}
		else if (c.x + c.radius > right)
		{
			c.x = right - c.radius;
			c.vx = -fabsf(c.vx);
		}

		if (c.y - c.radius < top)
		{
			c.y = top + c.radius;
			c.vy = fabsf(c.vy);
		}
		else if (c.y + c.radius > bottom)
		{
			c.y = bottom - c.radius;
			c.vy = -fabsf(c.vy);
		}
	}

	Matrix4x4 scaleMat;
	const float scaleVal = 1.0f + m_delta_scale;
	scaleMat.SetScale(Vector3D(scaleVal, scaleVal, scaleVal));

	Matrix4x4 rotX; rotX.SetRotationX(m_rotation_x);
	Matrix4x4 rotY; rotY.SetRotationY(m_rotation_y);

	Matrix4x4 transMat;
	transMat.SetTranslation(Vector3D(m_delta_pos, 0.0f, 0.0f));

	Matrix4x4 world = rotY;
	world *= rotX;
	world *= scaleMat;
	world *= transMat;

	cc.m_world = world;

	cc.m_view.SetIdentity();
	cc.m_projection.setOrthoLH(
		(this->getClientWindowRect().right - this->getClientWindowRect().left) / 400.0f,
		(this->getClientWindowRect().bottom - this->getClientWindowRect().top) / 400.0f,
		-4.0f, 4.0f);

	if (m_cb)
	{
		m_cb->update(GraphicsEngine::get()->getImmediateDeviceContext(), &cc);
		GraphicsEngine::getInstance()->getImmediateDeviceContext()->setConstantBuffer(m_vs, m_cb);
	}

	if (!m_circles.empty())
	{
		DebugLogLocal("Circles: count=%zu (first x=%.1f y=%.1f r=%.1f)", m_circles.size(), m_circles[0].x, m_circles[0].y, m_circles[0].radius);
	}
}

void AppWindow::onCreate()
{
	DebugLog("AppWindow::onCreate()");
	createGraphicsWindow();
}

bool AppWindow::createGraphicsWindow()
{
	DebugLog("createGraphicsWindow: initializing GraphicsEngine");

	DebugLog("createGraphicsWindow: registering AppWindow as input listener");
	InputSystem::get()->addListener(this);
	DebugLog("createGraphicsWindow: registered AppWindow as input listener");

	GraphicsEngine::initialize();

	GraphicsEngine* graphics = GraphicsEngine::getInstance();
	if (!graphics)
	{
		DebugLog("createGraphicsWindow: GraphicsEngine::getInstance() returned null");
		return false;
	}
	DebugLog("createGraphicsWindow: GraphicsEngine instance OK (%p)", graphics);

	m_swap_chain = graphics->createSwapChain();
	if (!m_swap_chain)
	{
		DebugLog("createGraphicsWindow: createSwapChain() returned null");
		return false;
	}
	DebugLog("createGraphicsWindow: swap chain created (%p)", m_swap_chain);

	RECT rc = this->getClientWindowRect();
	if (!m_swap_chain->init(this->m_hwnd, rc.right - rc.left, rc.bottom - rc.top))
	{
		DebugLog("createGraphicsWindow: swap chain init failed (width=%d height=%d)", rc.right - rc.left, rc.bottom - rc.top);
		return false;
	}
	DebugLog("createGraphicsWindow: swap chain initialized (w=%d h=%d)", rc.right - rc.left, rc.bottom - rc.top);

	vertex list[] =
	{
		{ Vector3D(-0.5f, -0.5f, -0.5f), Vector3D(0.0f, 0.0f, 0.0f), Vector3D(0.0f, 0.0f, 0.0f) }, 
		{ Vector3D(0.5f, -0.5f, -0.5f), Vector3D(1.0f, 0.0f, 0.0f), Vector3D(1.0f, 0.0f, 0.0f) }, 
		{ Vector3D(0.5f,  0.5f, -0.5f), Vector3D(1.0f, 1.0f, 0.0f), Vector3D(1.0f, 1.0f, 0.0f) }, 
		{ Vector3D(-0.5f,  0.5f, -0.5f), Vector3D(0.0f, 1.0f, 0.0f), Vector3D(0.0f, 1.0f, 0.0f) }, 
		{ Vector3D(-0.5f, -0.5f,  0.5f), Vector3D(0.0f, 0.0f, 1.0f), Vector3D(0.0f, 0.0f, 1.0f) }, 
		{ Vector3D(0.5f, -0.5f,  0.5f), Vector3D(1.0f, 0.0f, 1.0f), Vector3D(1.0f, 0.0f, 1.0f) }, 
		{ Vector3D(0.5f,  0.5f,  0.5f), Vector3D(1.0f, 1.0f, 1.0f), Vector3D(1.0f, 1.0f, 1.0f) }, 
		{ Vector3D(-0.5f,  0.5f,  0.5f), Vector3D(0.0f, 1.0f, 1.0f), Vector3D(0.0f, 1.0f, 1.0f) }  
	};

	DebugLog("createGraphicsWindow: creating vertex buffer");
	m_vb = graphics->createVertexBuffer();
	if (!m_vb)
	{
		DebugLog("createGraphicsWindow: createVertexBuffer() returned null");
		return false;
	}
	DebugLog("createGraphicsWindow: vertex buffer created (%p)", m_vb);
	UINT size_list = ARRAYSIZE(list);

	unsigned int index_list[] =
	{
		// Front face 
		4, 5, 6,
		6, 7, 4,

		// Back face 
		1, 0, 3,
		3, 2, 1,

		// Left face
		0, 4, 7,
		7, 3, 0,

		// Right face
		5, 1, 2,
		2, 6, 5,

		// Top face 
		3, 7, 6,
		6, 2, 3,

		// Bottom face
		0, 1, 5,
		5, 4, 0
	};

	m_ib = GraphicsEngine::get()->createIndexBuffer();
	if (!m_ib)
	{
		DebugLog("createGraphicsWindow: createIndexBuffer() returned null");
		return false;
	}
	UINT size_index_list = ARRAYSIZE(index_list);
	m_ib->load(index_list, sizeof(unsigned int), size_index_list);

	void* vertex_shader_byte_code = nullptr;
	size_t vertex_shader_size = 0;
	DebugLog("createGraphicsWindow: compiling vertex shader '%ls' entry '%s'", L"VertexShader.hlsl", "vsmain");
	if (!graphics->compileVertexShader(L"VertexShader.hlsl", "vsmain", &vertex_shader_byte_code, &vertex_shader_size))
	{
		DebugLog("createGraphicsWindow: compileVertexShader failed");
		return false;
	}
	DebugLog("createGraphicsWindow: vertex shader compiled (size=%zu bytes)", vertex_shader_size);

	m_vs = graphics->createVertexShader(vertex_shader_byte_code, vertex_shader_size);
	if (!m_vs)
	{
		graphics->releaseCompiledShader();
		DebugLog("createGraphicsWindow: createVertexShader failed");
		return false;
	}
	DebugLog("createGraphicsWindow: vertex shader created (%p)", m_vs);

	if (!m_vb->load(list, sizeof(vertex), ARRAYSIZE(list), vertex_shader_byte_code, vertex_shader_size))
	{
		graphics->releaseCompiledShader();
		DebugLog("createGraphicsWindow: m_vb->load() failed (first call)");
		return false;
	}
	DebugLog("createGraphicsWindow: m_vb->load() succeeded (first call)");

	graphics->releaseCompiledShader();

	void* pixel_shader_byte_code = nullptr;
	size_t pixel_shader_size = 0;
	DebugLog("createGraphicsWindow: compiling pixel shader '%ls' entry '%s'", L"PixelShader.hlsl", "psmain");
	if (!graphics->compilePixelShader(L"PixelShader.hlsl", "psmain", &pixel_shader_byte_code, &pixel_shader_size))
	{
		DebugLog("createGraphicsWindow: compilePixelShader failed");
		return false;
	}
	DebugLog("createGraphicsWindow: pixel shader compiled (size=%zu bytes)", pixel_shader_size);

	m_ps = graphics->createPixelShader(pixel_shader_byte_code, pixel_shader_size);
	if (!m_ps)
	{
		graphics->releaseCompiledShader();
		DebugLog("createGraphicsWindow: createPixelShader returned null");
		return false;
	}
	DebugLog("createGraphicsWindow: pixel shader created (%p)", m_ps);

	graphics->releaseCompiledShader();

	constant cc = {};
	cc.m_time = 0.0f;

	m_cb = graphics->createConstantBuffer();
	if (!m_cb)
	{
		graphics->releaseCompiledShader();
		DebugLog("createGraphicsWindow: createConstantBuffer returned null");
		return false;
	}
	DebugLog("createGraphicsWindow: constant buffer created (%p)", m_cb);

	if (!m_cb->load(&cc, sizeof(constant)))
	{
		m_cb->release();
		delete m_cb;
		m_cb = nullptr;
		DebugLog("createGraphicsWindow: m_cb->load() failed");
		return false;
	}
	DebugLog("createGraphicsWindow: constant buffer loaded");

	DebugLog("createGraphicsWindow: initialization complete");
	return true;
}

void AppWindow::onUpdate()
{
	if (!m_swap_chain)
	{
		if (!s_logged_missing_resources)
		{
			s_logged_missing_resources = true;
			DebugLog("onUpdate: missing resource(s): swap=%p", m_swap_chain);
		}
		return;
	}

	Window::onUpdate();

	InputSystem::get()->update();

	if (!s_logged_render_started)
	{
		s_logged_render_started = true;
		DebugLog("onUpdate: rendering started (swap chain OK)");
	}

	GraphicsEngine::getInstance()->getImmediateDeviceContext()->clearRenderTargetColor(
		this->m_swap_chain, 0.0f, 0.0f, 0.0f, 1.0f);

	RECT rc = this->getClientWindowRect();
	GraphicsEngine::getInstance()->getImmediateDeviceContext()->setViewportSize(
		rc.right - rc.left, rc.bottom - rc.top);

	updateQuadPosition();

	GraphicsEngine* graphics = GraphicsEngine::getInstance();
	DeviceContext* ctx = graphics->getImmediateDeviceContext();
	ctx->setVertexShader(m_vs);
	ctx->setPixelShader(m_ps);

	void* vs_blob = nullptr;
	size_t vs_blob_size = 0;
	bool vsCompiled = graphics->compileVertexShader(L"VertexShader.hlsl", "vsmain", &vs_blob, &vs_blob_size);
	if (!vsCompiled)
	{
		DebugLogLocal("onUpdate: compileVertexShader failed; skipping circle draws");
	}
	else
	{
		const float width_f  = static_cast<float>(rc.right - rc.left);
		const float height_f = static_cast<float>(rc.bottom - rc.top);

		for (const auto &c : m_circles)
		{
			const float left_px   = c.x - c.radius;
			const float right_px  = c.x + c.radius;
			const float top_px    = c.y - c.radius;
			const float bottom_px = c.y + c.radius;

			auto toNDC = [&](float px, float py) -> Vector3D {
				float nx = (px / width_f) * 2.0f - 1.0f;
				float ny = 1.0f - (py / height_f) * 2.0f; 
				return Vector3D(nx, ny, 0.0f);
			};

			Vector3D tl = toNDC(left_px,  top_px);    
			Vector3D tr = toNDC(right_px, top_px);    
			Vector3D bl = toNDC(left_px,  bottom_px); 
			Vector3D br = toNDC(right_px, bottom_px);

			Vector3D white(1.0f, 1.0f, 1.0f);
			vertex verts[6];

			verts[0].position = tl; verts[0].color0 = white; verts[0].color1 = white;
			verts[1].position = br; verts[1].color0 = white; verts[1].color1 = white;
			verts[2].position = bl; verts[2].color0 = white; verts[2].color1 = white;

			verts[3].position = tl; verts[3].color0 = white; verts[3].color1 = white;
			verts[4].position = tr; verts[4].color0 = white; verts[4].color1 = white;
			verts[5].position = br; verts[5].color0 = white; verts[5].color1 = white;


			VertexBuffer* tempVB = graphics->createVertexBuffer();
			if (!tempVB) continue;

			if (!tempVB->load(verts, sizeof(vertex), 6, vs_blob, vs_blob_size))
			{
				tempVB->release();
				delete tempVB;
				continue;
			}


			constant cc = {};
			cc.m_world.SetIdentity();
			cc.m_view.SetIdentity();
			cc.m_projection.SetIdentity();
			cc.m_time = 0.0f;
			cc.circle_x = c.x;
			cc.circle_y = c.y;
			cc.circle_radius = c.radius;

			if (m_cb)
			{
				m_cb->update(ctx, &cc);
				ctx->setConstantBuffer(m_vs, m_cb);
				ctx->setConstantBuffer(m_ps, m_cb);
			}

			ctx->setVertexBuffer(tempVB);
			ctx->drawTriangleList(6, 0);

			tempVB->release();
			delete tempVB;
		}

		graphics->releaseCompiledShader();
	}

	m_swap_chain->present(true);

	m_old_delta = m_new_delta;
	m_new_delta = ::GetTickCount();
	m_delta_time = (m_old_delta)?((m_new_delta - m_old_delta)/1000.0f):0;
}

void AppWindow::onDestroy()
{
	Window::onDestroy();
	DebugLog("onDestroy: cleaning up resources");

	if (m_vb)
	{
		m_vb->release();
		delete m_vb;
		m_vb = nullptr;
		DebugLog("onDestroy: vertex buffer released");
	}

	if (m_ib)
	{
		m_ib->release();
		delete m_ib;
		m_ib = nullptr;
		DebugLog("onDestroy: index buffer released");
	}

	if (m_cb)
	{
		m_cb->release();
		delete m_cb;
		m_cb = nullptr;
		DebugLog("onDestroy: constant buffer released");
	}

	if (m_vs)
	{
		m_vs->release();
		m_vs = nullptr;
		DebugLog("onDestroy: vertex shader released");
	}

	if (m_ps)
	{
		m_ps->release();
		m_ps = nullptr;
		DebugLog("onDestroy: pixel shader released");
	}

	if (m_swap_chain)
	{
		m_swap_chain->release();
		delete m_swap_chain;
		m_swap_chain = nullptr;
		DebugLog("onDestroy: swap chain released");
	}

	GraphicsEngine::destroy();
	DebugLog("onDestroy: GraphicsEngine destroyed");
}

void AppWindow::onFocus()
{
	InputSystem::get()->addListener(this);
}

void AppWindow::onKillFocus()
{
	InputSystem::get()->removeListener(this);
}

void AppWindow::onKeyDown(int key)
{
	DebugLog("AppWindow::onKeyDown key=%d (0x%02X)", key, key);

	if (key == VK_SPACE || key == ' ')
	{
		RECT rc = this->getClientWindowRect();
		const float cx = (rc.right - rc.left) / 2.0f;
		const float cy = (rc.bottom - rc.top) / 2.0f;

		static std::mt19937 rng(static_cast<unsigned>(::GetTickCount()));
		std::uniform_real_distribution<float> velDist(-200.0f, 200.0f);
		std::uniform_real_distribution<float> radDist(8.0f, 32.0f);

		Circle c;
		c.x = cx;
		c.y = cy;
		c.vx = velDist(rng);
		c.vy = velDist(rng);
		c.radius = radDist(rng);

		m_circles.push_back(c);
		DebugLogLocal("Spawned circle count=%zu x=%.1f y=%.1f r=%.1f vx=%.1f vy=%.1f", m_circles.size(), c.x, c.y, c.radius, c.vx, c.vy);
		return;
	}

	if (key == VK_BACK)
	{
		if (!m_circles.empty())
		{
			m_circles.pop_back();
			DebugLogLocal("Removed last circle; remaining=%zu", m_circles.size());
		}
		return;
	}

	if (key == VK_DELETE)
	{
		if (!m_circles.empty())
		{
			m_circles.clear();
			DebugLogLocal("Cleared all circles");
		}
		return;
	}

	if (key == VK_ESCAPE)
	{
		DebugLogLocal("Esc pressed - exiting");
		::PostQuitMessage(0);
		return;
	}

	const float rotationSpeed = 2.5f;
	if (key == 'W') {
		m_rotation_x += m_delta_time * 1.0f;
		m_rot_vel_x = rotationSpeed;
	}
	else if (key == 'S') {
		m_rotation_x -= m_delta_time * 1.0f;
		m_rot_vel_x = -rotationSpeed;
	}
	else if (key == 'A') {
		m_rotation_y += m_delta_time * 1.0f;
		m_rot_vel_y = rotationSpeed;
	}
	else if (key == 'D') {
		m_rotation_y -= m_delta_time * 1.0f;
		m_rot_vel_y = -rotationSpeed;
	}
}

void AppWindow::onKeyUp(int key)
{
	DebugLog("AppWindow::onKeyUp key=%d (0x%02X)", key, key);

	if (key == 'W' || key == 'S') {
		m_rot_vel_x = 0.0f;
	}
	if (key == 'A' || key == 'D') {
		m_rot_vel_y = 0.0f;
	}
}

void AppWindow::onLeftMouseDown(const Point& /*delta_mouse_pos*/)
{
}
void AppWindow::onLeftMouseUp(const Point& /*delta_mouse_pos*/)
{
}
void AppWindow::onRightMouseDown(const Point& /*delta_mouse_pos*/)
{
}
void AppWindow::onRightMouseUp(const Point& /*delta_mouse_pos*/)
{
}
void AppWindow::onMouseMove(const Point& /*delta_mouse_pos*/)
{
}

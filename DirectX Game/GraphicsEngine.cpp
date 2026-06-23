#include "GraphicsEngine.h"
#include "SwapChain.h"
#include "DeviceContext.h"
#include "VertexBuffer.h"
#include "ConstantBuffer.h"
#include "IndexBuffer.h"
#include "VertexShader.h"
#include "PixelShader.h"
#include "Debug.h"            
#include <d3dcompiler.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dxgi.lib")

GraphicsEngine* GraphicsEngine::sharedInstance = nullptr;

GraphicsEngine::GraphicsEngine() : m_d3dDevice(nullptr), m_imm_context(nullptr),
    m_dxgiDevice(nullptr), m_dxgiAdapter(nullptr), m_dxgiFactory(nullptr),
    m_imm_device_context(nullptr), m_vs(nullptr), m_ps(nullptr),
    m_vsblob(nullptr), m_psblob(nullptr), m_blob(nullptr)
{
}

bool GraphicsEngine::init()
{
    D3D_DRIVER_TYPE driverTypes[] =
    {
        D3D_DRIVER_TYPE_HARDWARE,
        D3D_DRIVER_TYPE_WARP,
        D3D_DRIVER_TYPE_REFERENCE,
    };
    UINT num_driver_types = ARRAYSIZE(driverTypes);
    D3D_FEATURE_LEVEL featureLevels[] =
    {
        D3D_FEATURE_LEVEL_11_0
    };
    UINT num_feature_levels = ARRAYSIZE(featureLevels);

    HRESULT res = 0;
    for (UINT driver_type_index = 0; driver_type_index < num_driver_types; driver_type_index++)
    {
        res = D3D11CreateDevice(NULL, driverTypes[driver_type_index], NULL, NULL, featureLevels, num_feature_levels, D3D11_SDK_VERSION, &m_d3dDevice, &m_featureLevel, &m_imm_context);

        if (SUCCEEDED(res))
        {
            break;
        }
    }

    if (FAILED(res))
    {
        LOG("GraphicsEngine::init - D3D11CreateDevice failed HR=0x%08X", res);
        return false;
    }

    m_d3dDevice->QueryInterface(__uuidof(IDXGIDevice), (void**)&m_dxgiDevice);
    m_dxgiDevice->GetParent(__uuidof(IDXGIAdapter), (void**)&m_dxgiAdapter);
    m_dxgiAdapter->GetParent(__uuidof(IDXGIFactory), (void**)&m_dxgiFactory);

    m_imm_device_context = new DeviceContext(m_imm_context);

    return true;
}



bool GraphicsEngine::release()
{
	if(m_vsblob) m_vsblob->Release();
	if(m_psblob) m_psblob->Release();
	if(m_vs) m_vs->Release();
	if(m_ps) m_ps->Release();
	
	if(m_imm_device_context)
	{
		m_imm_device_context->release();
		delete m_imm_device_context;
		m_imm_device_context = nullptr;
	}
	if(m_dxgiFactory) m_dxgiFactory->Release();
	if(m_dxgiAdapter) m_dxgiAdapter->Release();
	if(m_dxgiDevice) m_dxgiDevice->Release();
	if(m_imm_context) m_imm_context->Release();
	if(m_d3dDevice) m_d3dDevice->Release();
	return true;
}

GraphicsEngine::~GraphicsEngine()
{
}

SwapChain* GraphicsEngine::createSwapChain()
{
	return new SwapChain();
}

VertexBuffer* GraphicsEngine::createVertexBuffer()
{
	return new VertexBuffer();
}

ConstantBuffer* GraphicsEngine::createConstantBuffer()
{
	return new ConstantBuffer();
}

IndexBuffer* GraphicsEngine::createIndexBuffer()
{
    return new IndexBuffer();
}

VertexShader* GraphicsEngine::createVertexShader(const void* shader_byte_code, size_t byte_code_size)
{
	VertexShader* vs = new VertexShader();

	if(!vs->init(shader_byte_code, byte_code_size))
	{
		vs->release();
		return nullptr;
	}
	return vs;
}

PixelShader* GraphicsEngine::createPixelShader(const void* shader_byte_code, size_t byte_code_size)
{
	PixelShader* ps = new PixelShader();

	if (!ps->init(shader_byte_code, byte_code_size))
	{
		ps->release();
		return nullptr;
	}
	return ps;
}

bool GraphicsEngine::compileVertexShader(const wchar_t* file_name, const char* entry_point_name, void** shader_byte_code, size_t* byte_code_size)
{
    ID3DBlob* error_blob = nullptr;
    HRESULT hr = D3DCompileFromFile(file_name, nullptr, nullptr, entry_point_name, "vs_5_0", 0, 0, &m_blob, &error_blob);

    if (!SUCCEEDED(hr))
    {
        if (error_blob)
        {
            LOG("compileVertexShader: HLSL error:\n%s", static_cast<const char*>(error_blob->GetBufferPointer()));
            error_blob->Release();
        }
        else
        {
            LOG("compileVertexShader: D3DCompileFromFile failed HR=0x%08X", hr);
        }
        return false;
    }

    *shader_byte_code = m_blob->GetBufferPointer();
    *byte_code_size = m_blob->GetBufferSize();

    LOG("compileVertexShader: compiled '%ls' entry '%s' (%zu bytes)", file_name, entry_point_name, *byte_code_size);
    return true;
}

bool GraphicsEngine::compilePixelShader(const wchar_t* file_name, const char* entry_point_name, void** shader_byte_code, size_t* byte_code_size)
{
    ID3DBlob* error_blob = nullptr;
    HRESULT hr = D3DCompileFromFile(file_name, nullptr, nullptr, entry_point_name, "ps_5_0", 0, 0, &m_blob, &error_blob);

    if (!SUCCEEDED(hr))
    {
        if (error_blob)
        {
            LOG("compilePixelShader: HLSL error:\n%s", static_cast<const char*>(error_blob->GetBufferPointer()));
            error_blob->Release();
        }
        else
        {
            LOG("compilePixelShader: D3DCompileFromFile failed HR=0x%08X", hr);
        }
        return false;
    }

    *shader_byte_code = m_blob->GetBufferPointer();
    *byte_code_size = m_blob->GetBufferSize();

    LOG("compilePixelShader: compiled '%ls' entry '%s' (%zu bytes)", file_name, entry_point_name, *byte_code_size);
    return true;
}

void GraphicsEngine::releaseCompiledShader()
{
    if (m_blob) { m_blob->Release(); m_blob = nullptr; }
}

DeviceContext* GraphicsEngine::getImmediateDeviceContext()
{
	return m_imm_device_context;
}

GraphicsEngine* GraphicsEngine::getInstance()
{
	return sharedInstance;
}

void GraphicsEngine::initialize()
{
	if (sharedInstance == nullptr)
	{
		sharedInstance = new GraphicsEngine();
		sharedInstance->init();
	}
}

void GraphicsEngine::destroy()
{
	if (sharedInstance != nullptr)
	{
		sharedInstance->release();
		delete sharedInstance;
		sharedInstance = nullptr;
	}
}

GraphicsEngine* GraphicsEngine::get()
{
	return getInstance();
}

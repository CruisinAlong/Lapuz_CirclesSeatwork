#include "SwapChain.h"
#include "GraphicsEngine.h"
#include "Debug.h"

SwapChain::SwapChain() : m_swap_chain(nullptr), m_rtv(nullptr)
{
}

SwapChain::~SwapChain()
{
}

bool SwapChain::init(HWND hwnd, UINT width, UINT height)
{
    LOG("SwapChain::init hwnd=%p width=%u height=%u", hwnd, width, height);

    ID3D11Device* device = GraphicsEngine::get()->m_d3dDevice;
    DXGI_SWAP_CHAIN_DESC desc;
    ZeroMemory(&desc, sizeof(desc));
    desc.BufferCount = 1;
    desc.BufferDesc.Width = width;
    desc.BufferDesc.Height = height;
    desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BufferDesc.RefreshRate.Numerator = 60;
    desc.BufferDesc.RefreshRate.Denominator = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.OutputWindow = hwnd;
    desc.SampleDesc.Count = 1;
    desc.SampleDesc.Quality = 0;
    desc.Windowed = TRUE;

    HRESULT hr = GraphicsEngine::get()->m_dxgiFactory->CreateSwapChain(device, &desc, &m_swap_chain);

    if (FAILED(hr))
    {
        LOG("SwapChain::init CreateSwapChain failed HR=0x%08X", hr);
        return false;
    }

    ID3D11Texture2D* buffer = nullptr;
    hr = m_swap_chain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&buffer);

    if (FAILED(hr))
    {
        LOG("SwapChain::init GetBuffer failed HR=0x%08X", hr);
        return false;
    }

    hr = device->CreateRenderTargetView(buffer, NULL, &m_rtv);
    buffer->Release();

    if (FAILED(hr))
    {
        LOG("SwapChain::init CreateRenderTargetView failed HR=0x%08X", hr);
        return false;
    }

    LOG("SwapChain::init succeeded m_rtv=%p", m_rtv);
    return true;
}

bool SwapChain::present(bool vsync)
{
    if (!m_swap_chain) {
        LOG("SwapChain::present called but m_swap_chain is null");
        return false;
    }
    m_swap_chain->Present(vsync ? 1 : 0, 0);
    return true;
}

bool SwapChain::release()
{
    if (m_rtv)
    {
        m_rtv->Release();
        m_rtv = nullptr;
    }
    if (m_swap_chain)
    {
        m_swap_chain->Release();
        m_swap_chain = nullptr;
    }
    return true;
}

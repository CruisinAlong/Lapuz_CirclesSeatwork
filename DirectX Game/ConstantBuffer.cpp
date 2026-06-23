#include "ConstantBuffer.h"
#include "GraphicsEngine.h"
#include "DeviceContext.h"
#include "Debug.h"

ConstantBuffer::ConstantBuffer() : m_buffer(nullptr)
{
    LOG("ConstantBuffer::ctor");
}

ConstantBuffer::~ConstantBuffer()
{
    if (m_buffer)
    {
        m_buffer->Release();
        m_buffer = nullptr;
    }
    LOG("ConstantBuffer::dtor");
}

bool ConstantBuffer::load(void* buffer, UINT size_buffer)
{
    LOG("ConstantBuffer::load size_buffer=%u", size_buffer);

    if (m_buffer)
    {
        m_buffer->Release();
        m_buffer = nullptr;
    }

    UINT alignedSize = ((size_buffer + 15) / 16) * 16;
    LOG("ConstantBuffer::load alignedSize=%u", alignedSize);

    D3D11_BUFFER_DESC buff_desc = {};
    buff_desc.Usage = D3D11_USAGE_DEFAULT;
    buff_desc.ByteWidth = alignedSize;
    buff_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    buff_desc.CPUAccessFlags = 0;
    buff_desc.MiscFlags = 0;
    buff_desc.StructureByteStride = 0;

    D3D11_SUBRESOURCE_DATA init_data = {};
    init_data.pSysMem = buffer;

    HRESULT hr = GraphicsEngine::get()->m_d3dDevice->CreateBuffer(&buff_desc, &init_data, &m_buffer);
    if (FAILED(hr)) {
        LOG("ConstantBuffer::load CreateBuffer failed HR=0x%08X", hr);
        return false;
    }

    LOG("ConstantBuffer::load succeeded m_buffer=%p", m_buffer);
    return true;
}

void ConstantBuffer::update(DeviceContext* context, void* buffer)
{
    if (!m_buffer || !context) {
        LOG("ConstantBuffer::update called with null m_buffer or context");
        return;
    }
    context->m_d3dContext->UpdateSubresource(this->m_buffer, 0, NULL, buffer, 0, 0);
}

bool ConstantBuffer::release()
{
    if (m_buffer)
    {
        m_buffer->Release();
        m_buffer = nullptr;
    }
    LOG("ConstantBuffer::release");
    return true;
}

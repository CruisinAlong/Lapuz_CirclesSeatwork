#include "VertexBuffer.h"
#include "GraphicsEngine.h"
#include "Debug.h"

VertexBuffer::VertexBuffer():m_layout(0),m_buffer(0)
{
}

bool VertexBuffer::load(void* list_vertices, UINT size_vertex, UINT size_list, void*shader_byte_code,UINT size_byte_shader)
{
    LOG("VertexBuffer::load size_vertex=%u size_list=%u bytecode=%p bytecodeSize=%u", size_vertex, size_list, shader_byte_code, size_byte_shader);

    if (m_buffer)m_buffer->Release();

    D3D11_BUFFER_DESC buff_desc = {};
    buff_desc.Usage = D3D11_USAGE_DEFAULT;
    buff_desc.ByteWidth = size_vertex * size_list;
    buff_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    buff_desc.CPUAccessFlags = 0;
    buff_desc.MiscFlags = 0;

    D3D11_SUBRESOURCE_DATA init_data = {};
    init_data.pSysMem = list_vertices;

    m_size_vertex = size_vertex;
    m_size_list = size_list;

    HRESULT hr = GraphicsEngine::get()->m_d3dDevice->CreateBuffer(&buff_desc, &init_data, &m_buffer);
    if (FAILED(hr)) {
        LOG("VertexBuffer::load CreateBuffer failed HR=0x%08X", hr);
        return false;
    }

    UINT toLog = (size_list < 3) ? size_list : 3;
    for (UINT i = 0; i < toLog; ++i)
    {
        char* base = reinterpret_cast<char*>(list_vertices) + i * size_vertex;
        float* f = reinterpret_cast<float*>(base);
        float px = f[0], py = f[1], pz = f[2];
        float c0x = f[3], c0y = f[4], c0z = f[5];
        float c1x = f[6], c1y = f[7], c1z = f[8];
        LOG("VertexBuffer::load vertex[%u] pos=(%f,%f,%f) color0=(%f,%f,%f) color1=(%f,%f,%f)", i, px, py, pz, c0x, c0y, c0z, c1x, c1y, c1z);
    }

    D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR",    0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR",    1, DXGI_FORMAT_R32G32B32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };

    UINT size_layout = ARRAYSIZE(layout);

    hr = GraphicsEngine::get()->m_d3dDevice->CreateInputLayout(&layout[0], size_layout, shader_byte_code, size_byte_shader, &m_layout);
    if(FAILED(hr)) {
        LOG("VertexBuffer::load CreateInputLayout failed HR=0x%08X", hr);
        return false;
    }

    LOG("VertexBuffer::load succeeded m_buffer=%p m_layout=%p", m_buffer, m_layout);
    return true;
}

UINT VertexBuffer::getSizeVertexList()
{
    return this->m_size_list;
}

bool VertexBuffer::release()
{
    if (m_layout)
    {
        m_layout->Release();
        m_layout = nullptr;
    }
    if (m_buffer)
    {
        m_buffer->Release();
        m_buffer = nullptr;
    }
    return true;
}

VertexBuffer::~VertexBuffer()
{
}

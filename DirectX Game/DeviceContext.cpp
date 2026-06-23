#include "DeviceContext.h"
#include "SwapChain.h"
#include "VertexBuffer.h"
#include "ConstantBuffer.h"
#include "IndexBuffer.h"
#include "VertexShader.h"
#include "PixelShader.h"
#include "Debug.h"

DeviceContext::DeviceContext(ID3D11DeviceContext* context) : m_d3dContext(context),
	m_boundVertexBuffer(nullptr),
	m_boundInputLayout(nullptr),
	m_boundVertexStride(0),
	m_vsConstantBuffer(nullptr),
	m_psConstantBuffer(nullptr)
{
}

bool DeviceContext::release()
{
    if (m_d3dContext)
    {
        m_d3dContext->Release();
        m_d3dContext = nullptr;
    }
    return true;
}

void DeviceContext::setVertexBuffer(VertexBuffer* vertex_buffer)
{
	if (!vertex_buffer) {
		LOG("DeviceContext::setVertexBuffer called with null vertex_buffer");
		return;
	}

	UINT stride = vertex_buffer->m_size_vertex;
	UINT offset = 0;

	if (vertex_buffer->m_buffer != m_boundVertexBuffer ||
		vertex_buffer->m_layout != m_boundInputLayout ||
		stride != m_boundVertexStride)
	{
		m_d3dContext->IASetVertexBuffers(0, 1, &vertex_buffer->m_buffer, &stride, &offset);
		m_d3dContext->IASetInputLayout(vertex_buffer->m_layout);

		m_boundVertexBuffer = vertex_buffer->m_buffer;
		m_boundInputLayout = vertex_buffer->m_layout;
		m_boundVertexStride = stride;

		LOG("DeviceContext::setVertexBuffer buffer=%p layout=%p stride=%u", vertex_buffer->m_buffer, vertex_buffer->m_layout, stride);
	}
}

void DeviceContext::clearRenderTargetColor(SwapChain* swap_chain, float red, float green, float blue, float alpha)
{
    FLOAT clear_color[] = { red, green, blue, alpha };
    m_d3dContext->OMSetRenderTargets(1, &swap_chain->m_rtv, NULL);
    m_d3dContext->ClearRenderTargetView(swap_chain->m_rtv, clear_color);
}

void DeviceContext::drawTriangleList(UINT vertex_count, UINT start_vertex_location)
{
    m_d3dContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_d3dContext->Draw(vertex_count, start_vertex_location);
}

void DeviceContext::drawIndexedTriangleList(UINT index_count, UINT start_vertex_location, UINT start_index_location)
{
	m_d3dContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	m_d3dContext->DrawIndexed(index_count, start_index_location, start_vertex_location);
}

void DeviceContext::drawTriangleStrip(UINT vertex_count, UINT start_vertex_location)
{
    m_d3dContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    m_d3dContext->Draw(vertex_count, start_vertex_location);
}

void DeviceContext::setViewportSize(UINT width, UINT height)
{
    D3D11_VIEWPORT vp = {};
    vp.Width = (FLOAT)width;
    vp.Height = (FLOAT)height;
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    vp.TopLeftX = 0.0f;
    vp.TopLeftY = 0.0f;
    m_d3dContext->RSSetViewports(1, &vp);
}

void DeviceContext::setVertexShader(VertexShader* vertex_shader)
{
    m_d3dContext->VSSetShader(vertex_shader->m_vs, nullptr, 0);
}

void DeviceContext::setPixelShader(PixelShader* pixel_shader)
{
    m_d3dContext->PSSetShader(pixel_shader->m_ps, nullptr, 0);
}

void DeviceContext::setConstantBuffer(VertexShader* vertex_shader, ConstantBuffer* buffer)
{
    if (!buffer) {
        LOG("DeviceContext::setConstantBuffer called with null buffer");
        return;
    }

	if (buffer->m_buffer != m_vsConstantBuffer) {
		m_d3dContext->VSSetConstantBuffers(0, 1, &buffer->m_buffer);
		m_vsConstantBuffer = buffer->m_buffer;
		LOG("DeviceContext::setConstantBuffer VS slot 0 buffer=%p", buffer->m_buffer);
	}
}

void DeviceContext::setConstantBuffer(PixelShader* pixel_shader, ConstantBuffer* buffer)
{
    if (!buffer) {
        LOG("DeviceContext::setConstantBuffer(Pixel) called with null buffer");
        return;
    }

	if (buffer->m_buffer != m_psConstantBuffer) {
		m_d3dContext->PSSetConstantBuffers(0, 1, &buffer->m_buffer);
		m_psConstantBuffer = buffer->m_buffer;
		LOG("DeviceContext::setConstantBuffer PS slot 0 buffer=%p", buffer->m_buffer);
	}
}

void DeviceContext::setIndexBuffer(IndexBuffer* index_buffer)
{
	m_d3dContext->IASetIndexBuffer(index_buffer->m_buffer, DXGI_FORMAT_R32_UINT, 0);
}

DeviceContext::~DeviceContext()
{
}
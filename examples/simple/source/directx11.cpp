#include "directx11.hpp"

namespace engine
{
	namespace directx11
	{
#define CHECK_HRESULT(code) do { const HRESULT hr = ((HRESULT)(code)); if(FAILED(hr)) return hr; } while(0)

		HRESULT enum_adapters(dxgi_adapter_class& adapter, const std::function<bool(UINT, const DXGI_ADAPTER_DESC&)>& callback)
		{
			com<IDXGIFactory2> factory;
			CHECK_HRESULT(CreateDXGIFactory2(0, IID_PPV_ARGS(factory.GetAddressOf())));
			for(UINT i = 0; SUCCEEDED(factory->EnumAdapters(i, adapter.ReleaseAndGetAddressOf())); ++i)
			{
				DXGI_ADAPTER_DESC desc;
				if(SUCCEEDED(adapter->GetDesc(&desc)) && callback(i, desc))
				{
					return S_OK;
				}
			}
			return DXGI_ERROR_NOT_FOUND;
		}


		HRESULT mesh::create(const base_device& device, const blob_class& vertex_data, const blob_class& index_data)
		{
			D3D11_BUFFER_DESC buffer_desc{ .Usage = D3D11_USAGE_IMMUTABLE };
			D3D11_SUBRESOURCE_DATA buffer_data{};

			buffer_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
			buffer_desc.ByteWidth = vertex_data->GetBufferSize();
			buffer_data.pSysMem = vertex_data->GetBufferPointer();
			CHECK_HRESULT(device.m_device->CreateBuffer(&buffer_desc, &buffer_data, this->m_vertex_buffer.ReleaseAndGetAddressOf()));

			buffer_desc.BindFlags = D3D11_BIND_INDEX_BUFFER;
			buffer_desc.ByteWidth = index_data->GetBufferSize();
			buffer_data.pSysMem = index_data->GetBufferPointer();
			CHECK_HRESULT(device.m_device->CreateBuffer(&buffer_desc, &buffer_data, this->m_index_buffer.ReleaseAndGetAddressOf()));
		}

		void mesh::draw(const base_device& device, UINT instance_count) const noexcept
		{
			static constexpr UINT strides[1]{ sizeof(float) * 8 }, offsets[1]{ 0 };
			device.m_context->IASetVertexBuffers(0, 1, this->m_vertex_buffer.GetAddressOf(), strides, offsets);
			device.m_context->IASetIndexBuffer(this->m_index_buffer.Get(), DXGI_FORMAT_R32_UINT, 0);

			D3D11_BUFFER_DESC buffer_desc{};
			this->m_index_buffer->GetDesc(&buffer_desc);
			device.m_context->DrawIndexedInstanced(buffer_desc.ByteWidth / sizeof(UINT), instance_count, 0, 0, 0);
		}

		HRESULT device::create(const dxgi_adapter_class& adapter, HWND window)
		{
			CHECK_HRESULT(D3D11CreateDevice(adapter.Get(), adapter ? D3D_DRIVER_TYPE_UNKNOWN : D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, this->m_device.ReleaseAndGetAddressOf(), nullptr, this->m_context.ReleaseAndGetAddressOf()));
			return this->resize(window, true);
		}

		HRESULT device::render(std::function<void(device&)> callback)
		{
			if(this->m_swap_chain && SUCCEEDED(this->m_swap_chain->Present(0, DXGI_PRESENT_TEST)))
			{
				callback(*this);
				return this->m_swap_chain->Present(0, 0);
			}
			return S_OK;
		}

		HRESULT device::resize(HWND window, bool change)
		{
			static constexpr UINT dxgi_swap_chain_flags = 0;
			if(this->m_swap_chain)
			{
				if(change)
				{
					this->m_context->OMSetRenderTargets(0, nullptr, nullptr);
					this->m_render_target_view.Reset();
					this->m_depth_stencil_view.Reset();
					CHECK_HRESULT(this->m_swap_chain->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, dxgi_swap_chain_flags));
					return this->create_views();
				}
				else
				{
					RECT rect;
					if(GetClientRect(window, &rect))
					{
						const CD3D11_VIEWPORT view_port(0.0f, 0.0f, static_cast<float>(rect.right - rect.left), static_cast<float>(rect.bottom - rect.top));
						this->m_context->RSSetViewports(1, &view_port);
					}
				}
			}
			else
			{
				const DXGI_SWAP_CHAIN_DESC1 desc{
					.Format = DXGI_FORMAT_B8G8R8A8_UNORM,
					.SampleDesc = { 1, 0 },
					.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT,
					.BufferCount = 2,
					.Scaling = DXGI_SCALING_STRETCH,
					.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD,
					.AlphaMode = DXGI_ALPHA_MODE_IGNORE,
					.Flags = dxgi_swap_chain_flags
				};

				com<IDXGIDevice> device;
				CHECK_HRESULT(this->m_device.As(&device));
				dxgi_adapter_class adapter;
				CHECK_HRESULT(device->GetAdapter(adapter.GetAddressOf()));
				com<IDXGIFactory2> factory;
				CHECK_HRESULT(adapter->GetParent(IID_PPV_ARGS(factory.GetAddressOf())));
				CHECK_HRESULT(factory->CreateSwapChainForHwnd(this->m_device.Get(), window, &desc, nullptr, nullptr, this->m_swap_chain.ReleaseAndGetAddressOf()));
				CHECK_HRESULT(factory->MakeWindowAssociation(window, DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES));
				return this->create_views();
			}
			return S_OK;
		}

		HRESULT device::create_views()
		{
			texture_2d_class render_target_view_buffer, depth_stencil_view_buffer;
			CHECK_HRESULT(this->m_swap_chain->GetBuffer(0, IID_PPV_ARGS(render_target_view_buffer.GetAddressOf())));
			CHECK_HRESULT(this->m_device->CreateRenderTargetView(render_target_view_buffer.Get(), nullptr, this->m_render_target_view.ReleaseAndGetAddressOf()));

			D3D11_TEXTURE2D_DESC desc{};
			render_target_view_buffer->GetDesc(&desc);
			desc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
			desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
			CHECK_HRESULT(this->m_device->CreateTexture2D(&desc, nullptr, depth_stencil_view_buffer.GetAddressOf()));
			CHECK_HRESULT(this->m_device->CreateDepthStencilView(depth_stencil_view_buffer.Get(), nullptr, this->m_depth_stencil_view.ReleaseAndGetAddressOf()));
			this->m_context->OMSetRenderTargets(1, this->m_render_target_view.GetAddressOf(), this->m_depth_stencil_view.Get());

			const CD3D11_VIEWPORT view_port(render_target_view_buffer.Get(), this->m_render_target_view.Get());
			this->m_context->RSSetViewports(1, &view_port);

			return S_OK;
		}

		void device::clear(float r, float g, float b, float a) noexcept
		{
			const float color[4]{ r, g, b, a };
			this->m_context->ClearRenderTargetView(this->m_render_target_view.Get(), color);
			this->m_context->ClearDepthStencilView(this->m_depth_stencil_view.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
		}
	}
}

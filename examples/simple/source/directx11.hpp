#pragma once

#include <memory>
#include <functional>

#include <wrl.h>
#include <d3d11_4.h>
#include <d3dcompiler.h>
#include <d2d1.h>
#include <dwrite.h>

namespace engine
{
	namespace directx11
	{
		template<typename type>
		using com = Microsoft::WRL::ComPtr<type>;

		using dxgi_adapter_class = com<IDXGIAdapter>;
		using dxgi_swap_chain_class = com<IDXGISwapChain1>;

		using device_class = com<ID3D11Device>;
		using device_context_class = com<ID3D11DeviceContext>;
		using render_target_view_class = com<ID3D11RenderTargetView>;
		using depth_stencil_view_class = com<ID3D11DepthStencilView>;
		using buffer_class = com<ID3D11Buffer>;
		using texture_2d_class = com<ID3D11Texture2D>;
		using input_layout_class = com<ID3D11InputLayout>;
		using vertex_shader_class = com<ID3D11VertexShader>;
		using pixel_shader_class = com<ID3D11PixelShader>;
		using shader_resource_view_class = com<ID3D11ShaderResourceView>;

		using blob_class = com<ID3DBlob>;

		HRESULT enum_adapters(dxgi_adapter_class&, const std::function<bool(UINT, const DXGI_ADAPTER_DESC&)>&);

		class base_device
		{
		public:
			device_class m_device;
			device_context_class m_context;
		};

		class material
		{
		public:
			void create_vertex_shader(const base_device&, const blob_class&);
			void create_pixel_shader(const base_device&, const blob_class&);
		private:
			input_layout_class m_input_layout;

			vertex_shader_class m_vertex_shader;
			buffer_class m_vertex_shader_buffers[D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT];
			shader_resource_view_class m_vertex_shader_srv[D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT];

			pixel_shader_class m_pixel_shader;
			buffer_class m_pixel_shader_buffers[D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT];
			shader_resource_view_class m_pixel_shader_srv[D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT];
		};

		class mesh
		{
		public:
			HRESULT create(const base_device& device, const blob_class& vertex_data, const blob_class& index_data);
			void draw(const base_device& device, UINT instance_count) const noexcept;
		private:
			buffer_class m_vertex_buffer;
			buffer_class m_index_buffer;
		};

		class device : public base_device
		{
		public:
			HRESULT create(const dxgi_adapter_class&, HWND);
			HRESULT render(std::function<void(device&)>);
			HRESULT resize(HWND hwnd, bool change);
		public:
			void clear(float r, float g, float b, float a) noexcept;
		private:
			HRESULT create_views();
		private:
			dxgi_swap_chain_class m_swap_chain;
			render_target_view_class m_render_target_view;
			depth_stencil_view_class m_depth_stencil_view;
		};
	}
}

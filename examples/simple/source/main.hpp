#pragma once

#include "engine.hpp"
#include <commctrl.h>
#pragma comment(lib, "comctl32.lib")
#include <strsafe.h>
#include <wrl.h>
#include <d3d11_4.h>
#pragma comment(lib, "d3d11.lib")
#include <d3dcompiler.h>
#pragma comment(lib, "d3dcompiler.lib")
#include <dxgi1_4.h>
#pragma comment(lib, "dxgi.lib")
#include <memory>
#include <vector>
#include <forward_list>
#include <algorithm>
#include <format>

namespace engine
{
	class critical_section
	{
	public:
		critical_section() noexcept
		{
			InitializeCriticalSection(&this->_critical_section);
		}

		virtual ~critical_section() noexcept
		{
			DeleteCriticalSection(&this->_critical_section);
		}

		void begin() noexcept
		{
			EnterCriticalSection(&this->_critical_section);
		}

		void end() noexcept
		{
			LeaveCriticalSection(&this->_critical_section);
		}
	private:
		CRITICAL_SECTION _critical_section;
	};

	class thread_handler : public critical_section
	{
	public:
		thread_handler() noexcept : _thread(CreateThread(nullptr, 0, _static_handler, this, 0, nullptr))
		{
		}

		virtual ~thread_handler() noexcept
		{
			WaitForSingleObject(this->_thread, INFINITE);
			CloseHandle(this->_thread);
		}

		virtual void handler() noexcept;
	private:
		static DWORD WINAPI _static_handler(LPVOID param) noexcept
		{
			reinterpret_cast<thread_handler*>(param)->handler();
			return 0;
		}
	private:
		HANDLE _thread;
	};

	template <typename type>
	using comptr_type = Microsoft::WRL::ComPtr<type>;

	using blob_type = comptr_type<ID3DBlob>;

	blob_type load_from_resource(HMODULE module, WORD resource_id) noexcept
	{
		blob_type result;
		if (const auto resource = FindResource(module, MAKEINTRESOURCE(resource_id), RT_RCDATA))
		{
			if (const auto memory = LoadResource(module, resource))
			{
				if (SUCCEEDED(D3DCreateBlob(SizeofResource(module, resource), result.GetAddressOf())))
				{
					const auto data = LockResource(memory);
					CopyMemory(result->GetBufferPointer(), data, result->GetBufferSize());
					UnlockResource(data);
				}
				FreeResource(resource);
			}
		}
		return result;
	}

	class d3d11reflection
	{
	public:
		using blob_type = comptr_type<ID3DBlob>;
		using reflection_type = comptr_type<ID3D11ShaderReflection>;

		using input_layout_type = comptr_type<ID3D11VertexShader>;
		using vertex_shader_type = comptr_type<ID3D11VertexShader>;
		using pixel_shader_type = comptr_type<ID3D11VertexShader>;

	public:
		d3d11reflection(LPCVOID data, SIZE_T size, LPCSTR target, LPCSTR entry_point)
		{
			error::throw_error(D3DCreateBlob(size, this->_blob.GetAddressOf()));
			CopyMemory(this->_blob->GetBufferPointer(), data, size);
			error::throw_error(D3DReflect(data, size, IID_PPV_ARGS(this->_reflection.GetAddressOf())));
		}

		input_layout_type create_input_layout(const d3d11renderer &renderer)
		{
			D3D11_SHADER_DESC shader_desc{};
			error::throw_error(this->_reflection->GetDesc(&shader_desc));
			std::vector<D3D11_INPUT_ELEMENT_DESC> input_element(shader_desc.InputParameters);
			for (UINT i = 0; i != input_element.size(); ++i)
			{
				static constexpr DXGI_FORMAT format[][5]{
					{DXGI_FORMAT_UNKNOWN, DXGI_FORMAT_R32_TYPELESS, DXGI_FORMAT_R32G32_TYPELESS, DXGI_FORMAT_R32G32B32_TYPELESS, DXGI_FORMAT_R32G32B32A32_TYPELESS},
					{DXGI_FORMAT_UNKNOWN, DXGI_FORMAT_R32_UINT, DXGI_FORMAT_R32G32_UINT, DXGI_FORMAT_R32G32B32_UINT, DXGI_FORMAT_R32G32B32A32_UINT},
					{DXGI_FORMAT_UNKNOWN, DXGI_FORMAT_R32_SINT, DXGI_FORMAT_R32G32_SINT, DXGI_FORMAT_R32G32B32_SINT, DXGI_FORMAT_R32G32B32A32_SINT},
					{DXGI_FORMAT_UNKNOWN, DXGI_FORMAT_R32_FLOAT, DXGI_FORMAT_R32G32_FLOAT, DXGI_FORMAT_R32G32B32_FLOAT, DXGI_FORMAT_R32G32B32A32_FLOAT},
				};

				D3D11_SIGNATURE_PARAMETER_DESC signature{};
				error::throw_error(this->_reflection->GetInputParameterDesc(i, &signature));
				input_element[i].SemanticName = signature.SemanticName;
				input_element[i].SemanticIndex = signature.SemanticIndex;
				input_element[i].Format = format[signature.ComponentType][__popcnt(signature.Mask & 0b1111)];
				input_element[i].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
			}
			input_layout_type result;
			error::throw_error(this->device()->CreateInputLayout(input_element.data(), input_element.size(), this->_blob->GetBufferPointer(), this->_blob->GetBufferSize(), result.GetAddressOf()));
		}
	private:
		static blob_type compile(LPCVOID data, SIZE_T size, LPCSTR target, LPCSTR entry_point)
		{
			blob_type result, error;
			if (FAILED(D3DCompile(data, size, nullptr, nullptr, nullptr, entry_point, target, D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, result.GetAddressOf(), error.GetAddressOf())))
			{
				throw std::runtime_error({ reinterpret_cast<LPCSTR>(error->GetBufferPointer()), error->GetBufferSize() });
			}
			return result;
		}
	private:
		blob_type _blob;
		reflection_type _reflection;
	};

	class d3d11material : public std::enable_shared_from_this<d3d11material>
	{
	public:
		using input_layout_type = comptr_type<ID3D11VertexShader>;
		using vertex_shader_type = comptr_type<ID3D11VertexShader>;
		using pixel_shader_type = comptr_type<ID3D11VertexShader>;

	public:
		void attach_input_layout(const input_layout_type &object)
		{
			this->_input_layout = object;
		}

		void attach_vertex_shader(const vertex_shader_type &object)
		{
			this->_vertex_shader = object;
		}

		void attach_pixel_shader(const pixel_shader_type &object)
		{
			this->_pixel_shader = object;
		}

		void attach_vertex_shader(const blob_type &blob)
		{
			Microsoft::WRL::ComPtr<ID3D11ShaderReflection> reflection;
			throw_error(D3DReflect(data, size, IID_PPV_ARGS(reflection.GetAddressOf())));

			D3D11_SHADER_DESC shader_desc{};
			throw_error(reflection->GetDesc(&shader_desc));

			D3D11_INPUT_ELEMENT_DESC shader_input_element[D3D11_IA_VERTEX_INPUT_STRUCTURE_ELEMENT_COUNT]{};
			const UINT shader_input_element_count = min(ARRAYSIZE(shader_input_element), shader_desc.InputParameters);
			for (UINT i = 0; i != shader_input_element_count; ++i)
			{
				D3D11_SIGNATURE_PARAMETER_DESC signature{};
				throw_code(reflection->GetInputParameterDesc(i, &signature));

				static constexpr DXGI_FORMAT format[][5]{
					{DXGI_FORMAT_UNKNOWN, DXGI_FORMAT_R32_TYPELESS, DXGI_FORMAT_R32G32_TYPELESS, DXGI_FORMAT_R32G32B32_TYPELESS, DXGI_FORMAT_R32G32B32A32_TYPELESS},
					{DXGI_FORMAT_UNKNOWN, DXGI_FORMAT_R32_UINT, DXGI_FORMAT_R32G32_UINT, DXGI_FORMAT_R32G32B32_UINT, DXGI_FORMAT_R32G32B32A32_UINT},
					{DXGI_FORMAT_UNKNOWN, DXGI_FORMAT_R32_SINT, DXGI_FORMAT_R32G32_SINT, DXGI_FORMAT_R32G32B32_SINT, DXGI_FORMAT_R32G32B32A32_SINT},
					{DXGI_FORMAT_UNKNOWN, DXGI_FORMAT_R32_FLOAT, DXGI_FORMAT_R32G32_FLOAT, DXGI_FORMAT_R32G32B32_FLOAT, DXGI_FORMAT_R32G32B32A32_FLOAT},
				};

				shader_input_element[i].SemanticName = signature.SemanticName;
				shader_input_element[i].SemanticIndex = signature.SemanticIndex;
				shader_input_element[i].Format = format[signature.ComponentType][__popcnt(signature.Mask & 0b1111)];
				shader_input_element[i].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
			}

			throw_code(this->device()->CreateInputLayout(shader_input_element, shader_input_element_count, data, size, this->_input_layout.ReleaseAndGetAddressOf()));
			throw_code(this->device()->CreateVertexShader(data, size, nullptr, this->_vertex_shader.ReleaseAndGetAddressOf()));
		}

	private:
		input_layout_type _input_layout;
		vertex_shader_type _vertex_shader;
		pixel_shader_type _pixel_shader;
	};

	class d3d11mesh : public std::enable_shared_from_this<d3d11mesh>
	{
	public:
		using buffer_type = comptr_type<ID3D11Buffer>;

	public:
		buffer_type &vertex_buffer() noexcept
		{
			return this->_vertex_buffer;
		}

		buffer_type &vertex_buffer() const noexcept
		{
			return this->_vertex_buffer;
		}

		buffer_type &index_buffer() noexcept
		{
			return this->_index_buffer;
		}

		buffer_type &index_buffer() const noexcept
		{
			return this->_index_buffer;
		}

	private:
		buffer_type _vertex_buffer, _index_buffer;
	};

	class d3d11renderer
	{
	public:
		using device_type = comptr_type<ID3D11Device>;
		using context_type = comptr_type<ID3D11DeviceContext>;
		using swap_chain_type = comptr_type<IDXGISwapChain1>;
		using render_target_view_type = comptr_type<ID3D11RenderTargetView>;
		using depth_stencil_view_type = comptr_type<ID3D11DepthStencilView>;
	public:
		explicit d3d11renderer(HWND hwnd)
		{
			egnine::
				throw_error(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, this->device().GetAddressOf(), nullptr, this->context().GetAddressOf()));
			this->_create_swap_chain(hwnd);
			SetWindowSubclass(hwnd, _static_handler, reinterpret_cast<UINT_PTR>(this), reinterpret_cast<DWORD_PTR>(this));
		}

		void clear(float red, float green, float blue, float alpha = 1.0f) const
		{
			const float color[4]{ red, green, blue, alpha };
			this->_device_context->ClearRenderTargetView(this->_render_target_view.Get(), color);
			this->_device_context->ClearDepthStencilView(this->_depth_stencil_view.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
		}

		std::shared_ptr<d3d11material> attach_material()
		{
			this->_list_material.push_front(std::make_shared<d3d11material>());
			return this->_list_material.front();
		}

		std::shared_ptr<d3d11mesh> attach_mesh()
		{
			this->_list_mesh.push_front(std::make_shared<d3d11mesh>());
			return this->_list_mesh.front();
		}

		void present()
		{
			if (SUCCEEDED(this->_swap_chain->Present(0, DXGI_PRESENT_TEST)))
			{
				throw_error(this->_swap_chain->Present(0, DXGI_PRESENT_ALLOW_TEARING));
			}
		}

	private:
		static LRESULT CALLBACK _static_handler(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam, UINT_PTR id, DWORD_PTR data) noexcept
		{
			switch (message)
			{
				case WM_SIZE:
				{
					if (wparam != SIZE_MINIMIZED)
					{
						if (auto _this = reinterpret_cast<d3d11renderer *>(data))
						{
							_this->_create_swap_chain(hwnd);
						}
					}
					break;
				}

				case WM_NCDESTROY:
				{
					RemoveWindowSubclass(hwnd, _static_handler, id);
					break;
				}
			}
			return DefSubclassProc(hwnd, message, wparam, lparam);
		}

		void _create_swap_chain(HWND hwnd)
		{
			this->_device_context->OMSetRenderTargets(0, nullptr, nullptr);
			this->_render_target_view.Reset();
			this->_depth_stencil_view.Reset();
			if (!this->_swap_chain || FAILED(this->_swap_chain->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, DEFAULT_SWAP_CHAIN_FLAGS)))
			{
				const DXGI_SWAP_CHAIN_DESC1 desc{
					.Format = DXGI_FORMAT_B8G8R8A8_UNORM,
					.SampleDesc = {1, 0},
					.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT,
					.BufferCount = 2,
					.Scaling = DXGI_SCALING_STRETCH,
					.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD,
					.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED,
					.Flags = DEFAULT_SWAP_CHAIN_FLAGS };

				comptr_type<IDXGIDevice> device;
				comptr_type<IDXGIAdapter> adapter;
				comptr_type<IDXGIFactory2> factory;
				throw_error(this->_device.As(&device));
				throw_error(device->GetAdapter(adapter.GetAddressOf()));
				throw_error(adapter->GetParent(IID_PPV_ARGS(factory.GetAddressOf())));
				throw_error(factory->CreateSwapChainForHwnd(this->_device.Get(), hwnd, &desc, nullptr, nullptr, this->_swap_chain.ReleaseAndGetAddressOf()));
				throw_error(factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES));
			}
			this->_create_views();
		}

		void _create_views()
		{
			comptr_type<ID3D11Texture2D> render_target_view_buffer, depth_stencil_view_buffer;
			throw_error(this->_swap_chain->GetBuffer(0, IID_PPV_ARGS(render_target_view_buffer.GetAddressOf())));

			D3D11_TEXTURE2D_DESC desc{};
			render_target_view_buffer->GetDesc(&desc);
			desc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
			desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
			throw_error(this->_device->CreateTexture2D(&desc, nullptr, depth_stencil_view_buffer.GetAddressOf()));

			throw_error(this->_device->CreateRenderTargetView(render_target_view_buffer.Get(), nullptr, this->_render_target_view.ReleaseAndGetAddressOf()));
			throw_error(this->_device->CreateDepthStencilView(depth_stencil_view_buffer.Get(), nullptr, this->_depth_stencil_view.ReleaseAndGetAddressOf()));
			this->_device_context->OMSetRenderTargets(1, this->_render_target_view.GetAddressOf(), this->_depth_stencil_view.Get());

			const CD3D11_VIEWPORT viewport(render_target_view_buffer.Get(), this->_render_target_view.Get());
			this->_device_context->RSSetViewports(1, &viewport);
		}

	private:
		static constexpr UINT DEFAULT_SWAP_CHAIN_FLAGS = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH | DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING | DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
		device_type _device;
		context_type _device_context;
		swap_chain_type _swap_chain;
		render_target_view_type _render_target_view;
		depth_stencil_view_type _depth_stencil_view;

		std::forward_list<std::shared_ptr<d3d11material>> _list_material;
		std::forward_list<std::shared_ptr<d3d11mesh>> _list_mesh;
	};
}

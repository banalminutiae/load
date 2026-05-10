#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "d3d11")
#pragma comment(lib, "d3dcompiler")

#define WIN32_LEAN_AND_MEAN

#include <windows.h>					
#include <d3d11.h>
#include <d3dcompiler.h>

WNDCLASS wc;
ID3D11Device* device;
ID3D11DeviceContext* devicecontext;

LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM w_param, LPARAM l_param) {
	switch (message) {
	case WM_KEYDOWN:
		if (w_param == VK_ESCAPE) {
			PostQuitMessage(0);
			return 0;
		}
		break;
	case WM_DESTROY: 
		PostQuitMessage(0);
		return 0;
	}
	
    return DefWindowProcA(window, message, w_param, l_param);
}

BOOL init_app(HINSTANCE instance) {
	wc = {0};
	wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = window_proc;
	wc.hInstance = instance;
	wc.hCursor = LoadCursor (nullptr, IDC_ARROW);
	wc.lpszClassName = "WindowClass";

	return RegisterClass(&wc);	
}

int CALLBACK WinMain(HINSTANCE instance, HINSTANCE prev_instance, LPSTR cmd_line, int show_code) {
	if (!init_app(instance)) {
		return 0;
	}

	HWND window_handle = CreateWindowExA(0, "WindowClass", "app", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, 0, 0, instance, 0);

	if (window_handle) {
		ShowWindow(window_handle, show_code);
	}
	
	//////////////////////////////////////////////////////////////////////////

	D3D_FEATURE_LEVEL featurelevels[] = { D3D_FEATURE_LEVEL_11_0 };
	
	DXGI_SWAP_CHAIN_DESC swapchaindesc = {0};
	swapchaindesc.BufferDesc.RefreshRate.Numerator   = 0;
	swapchaindesc.BufferDesc.RefreshRate.Denominator = 1;	
    swapchaindesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapchaindesc.SampleDesc.Count  = 1;
    swapchaindesc.BufferUsage       = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapchaindesc.BufferCount       = 2;
    swapchaindesc.OutputWindow      = window_handle;
    swapchaindesc.Windowed          = TRUE;
    swapchaindesc.SwapEffect        = DXGI_SWAP_EFFECT_FLIP_DISCARD;

	IDXGISwapChain *swapchain;

	D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT | D3D11_CREATE_DEVICE_DEBUG, featurelevels, ARRAYSIZE(featurelevels), D3D11_SDK_VERSION, &swapchaindesc, &swapchain, &device, nullptr, &devicecontext);

	swapchain->GetDesc(&swapchaindesc);

	ID3D11RenderTargetView* render_target_view;
	ID3D11Texture2D *framebuffer;

	swapchain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&framebuffer);

	device->CreateRenderTargetView(framebuffer, nullptr, &render_target_view);

	D3D11_RASTERIZER_DESC rasterizerdesc = { D3D11_FILL_SOLID, D3D11_CULL_NONE }; 

    ID3D11RasterizerState* rasterizerstate;

    device->CreateRasterizerState(&rasterizerdesc, &rasterizerstate);

	//////////////////////////////////////////////////////////////////////////
	
	D3D11_TEXTURE2D_DESC fb_desc;
	framebuffer->GetDesc(&fb_desc);

	enum Shape { CIRCLE = 0, TRIANGLE = 1, BOX = 2, UNION = 3, SUBTRACTION = 4, INTERSECTION = 5, XOR = 6 };

	struct CB_Constants {
		float aspect;
		float interior[3];
		float exterior[3];
		Shape shape;
	};

	float interior_color[3] = {0.65,0.85,1.0};
	float exterior_color[3] = {0.9, 0.6, 0.3};

	CB_Constants constants;
	constants.aspect = (float)fb_desc.Width / (float)fb_desc.Height;
	memcpy(constants.interior, interior_color, sizeof(interior_color));
	memcpy(constants.exterior, exterior_color, sizeof(exterior_color));
	constants.shape = CIRCLE;

	D3D11_BUFFER_DESC const_buf_desc= {0};
	const_buf_desc.ByteWidth = (sizeof(constants) + 15) & ~15u; // constant buffer size must be multiple of 16
    const_buf_desc.Usage     = D3D11_USAGE_DYNAMIC; 
    const_buf_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	const_buf_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	ID3D11Buffer* const_buf = nullptr;

	HRESULT cb_hr = device->CreateBuffer(&const_buf_desc, nullptr, &const_buf);

	if (FAILED(cb_hr)) {
		return 0;
	}

	MSG message;
	for (;;) {
		BOOL result = GetMessage(&message, 0, 0, 0);
		if (result <= 0) {
			devicecontext->ClearState();
			devicecontext->Flush();
			devicecontext->Release();
			devicecontext = nullptr;
			break;
		}
		TranslateMessage(&message);
		DispatchMessage(&message);

		D3D11_MAPPED_SUBRESOURCE mapped;
		devicecontext->Map(const_buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
		memcpy(mapped.pData, &constants, sizeof(constants));
		devicecontext->Unmap(const_buf, 0);

		D3D11_TEXTURE2D_DESC fb_desc;
		framebuffer->GetDesc(&fb_desc);

		D3D11_VIEWPORT viewport = { 0, 0, (float)fb_desc.Width, (float)fb_desc.Height, 0, 1 };
		devicecontext->RSSetViewports(1, &viewport);
		devicecontext->RSSetState(rasterizerstate);
		devicecontext->OMSetRenderTargets(1, &render_target_view, nullptr);

		devicecontext->Draw(3, 0);

		swapchain->Present(1, 0);
	}

	::DestroyWindow(window_handle);
    ::UnregisterClassW((LPCWSTR)wc.lpszClassName, wc.hInstance);
	
	return 0;
}

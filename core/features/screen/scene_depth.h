#pragma once

#include <d3d11.h>

namespace n_scene_depth
{
	struct view_t
	{
		ID3D11ShaderResourceView* m_srv = nullptr;
		UINT m_width = 0;
		UINT m_height = 0;
		UINT m_samples = 0;
	};

	bool install( );
	void on_draw( ID3D11DeviceContext* context );
	void on_present( const UINT width, const UINT height );
	bool get( view_t& out );
	void own( const bool on );
	void shutdown( );
}

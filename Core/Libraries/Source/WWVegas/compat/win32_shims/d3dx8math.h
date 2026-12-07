/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 TheSuperHackers
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// GenOnline @fix bobtista 05/12/2026 The D3DX math types the bgfx build uses, for platforms without the DirectX SDK.
// The non-inline functions are defined in WW3D2/D3DXMathBgfx.cpp.

#pragma once

#include <d3d8types.h>

#ifndef CONST
#define CONST const
#endif

struct D3DXVECTOR4
{
	D3DXVECTOR4() {}
	D3DXVECTOR4(FLOAT fx, FLOAT fy, FLOAT fz, FLOAT fw) : x(fx), y(fy), z(fz), w(fw) {}
	operator FLOAT* () { return &x; }
	operator CONST FLOAT* () const { return &x; }
	FLOAT x, y, z, w;
};

struct D3DXMATRIX : public D3DMATRIX
{
	D3DXMATRIX() {}
	D3DXMATRIX(CONST D3DMATRIX &mat) : D3DMATRIX(mat) {}
	FLOAT &operator () (unsigned row, unsigned col) { return m[row][col]; }
	FLOAT operator () (unsigned row, unsigned col) const { return m[row][col]; }
	operator FLOAT* () { return &_11; }
	operator CONST FLOAT* () const { return &_11; }
	D3DXMATRIX operator * (CONST D3DXMATRIX &mat) const;
	D3DXMATRIX &operator *= (CONST D3DXMATRIX &mat);
};

extern "C"
{
	D3DXMATRIX * WINAPI D3DXMatrixTranspose(D3DXMATRIX *out, CONST D3DXMATRIX *in);
	D3DXMATRIX * WINAPI D3DXMatrixMultiply(D3DXMATRIX *out, CONST D3DXMATRIX *a, CONST D3DXMATRIX *b);
	D3DXMATRIX * WINAPI D3DXMatrixScaling(D3DXMATRIX *out, FLOAT sx, FLOAT sy, FLOAT sz);
	D3DXMATRIX * WINAPI D3DXMatrixTranslation(D3DXMATRIX *out, FLOAT x, FLOAT y, FLOAT z);
	D3DXMATRIX * WINAPI D3DXMatrixInverse(D3DXMATRIX *out, FLOAT *det, CONST D3DXMATRIX *in);
}

inline D3DXMATRIX D3DXMATRIX::operator * (CONST D3DXMATRIX &mat) const
{
	D3DXMATRIX result;
	D3DXMatrixMultiply(&result, this, &mat);
	return result;
}

inline D3DXMATRIX &D3DXMATRIX::operator *= (CONST D3DXMATRIX &mat)
{
	D3DXMatrixMultiply(this, this, &mat);
	return *this;
}

inline D3DXMATRIX * D3DXMatrixIdentity(D3DXMATRIX *out)
{
	for (int r = 0; r < 4; ++r)
	{
		for (int c = 0; c < 4; ++c)
		{
			out->m[r][c] = (r == c) ? 1.0f : 0.0f;
		}
	}
	return out;
}

inline FLOAT D3DXVec4Dot(CONST D3DXVECTOR4 *a, CONST D3DXVECTOR4 *b)
{
	return a->x * b->x + a->y * b->y + a->z * b->z + a->w * b->w;
}

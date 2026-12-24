#include "W3DDevice/GameClient/GenOnlineShadowVolumeBatch.h"

#include "Common/Debug.h"
#include "WW3D2/dx8vertexbuffer.h"
#include "WW3D2/dx8indexbuffer.h"
#include "WW3D2/Renderer.h"
#include "WW3D2/shader.h"
#include "WW3D2/statistics.h"
#include "WWMath/matrix3d.h"

#include <cstdlib>
#include <cstring>
#include <vector>

namespace
{

// The vertex count fits the 16 bit vertex count of a buffer and the 16 bit indices of a chunk.
const Int kChunkVertices = 32768;
const Int kChunkIndices = 65535;

struct Chunk
{
	Chunk() : vertexBuffer(nullptr), indexBuffer(nullptr), uploaded(false)
	{
	}

	std::vector<Vector3> vertices;
	std::vector<UnsignedShort> indices;
	DX8VertexBufferClass *vertexBuffer;
	DX8IndexBufferClass *indexBuffer;
	Bool uploaded;
};

enum BatchState
{
	BatchState_Idle,
	BatchState_Collecting,
	BatchState_Replaying
};

BatchState s_state = BatchState_Idle;
std::vector<Chunk> s_chunks;
size_t s_activeChunks = 0;

void releaseChunkBuffers(Chunk &chunk)
{
	REF_PTR_RELEASE(chunk.indexBuffer);
	REF_PTR_RELEASE(chunk.vertexBuffer);
	chunk.uploaded = false;
}

Bool createChunkBuffers(Chunk &chunk)
{
	if (chunk.vertexBuffer != nullptr && chunk.indexBuffer != nullptr)
	{
		return TRUE;
	}
	releaseChunkBuffers(chunk);
	if (!Renderer::Has_Device())
	{
		return FALSE;
	}
	chunk.vertexBuffer = NEW_REF(DX8VertexBufferClass, (D3DFVF_XYZ, static_cast<unsigned short>(kChunkVertices), DX8VertexBufferClass::USAGE_DYNAMIC));
	chunk.indexBuffer = NEW_REF(DX8IndexBufferClass, (static_cast<unsigned short>(kChunkIndices), DX8IndexBufferClass::USAGE_DYNAMIC));
	if (chunk.vertexBuffer == nullptr || chunk.indexBuffer == nullptr)
	{
		releaseChunkBuffers(chunk);
		return FALSE;
	}
	return TRUE;
}

Bool uploadChunk(Chunk &chunk)
{
	if (!createChunkBuffers(chunk))
	{
		return FALSE;
	}
	const unsigned numVertices = static_cast<unsigned>(chunk.vertices.size());
	const unsigned numIndices = static_cast<unsigned>(chunk.indices.size());
	void *vertexData = Renderer::Try_Lock_Vertex_Buffer_Range(chunk.vertexBuffer, 0, numVertices, D3DLOCK_DISCARD);
	if (vertexData == nullptr)
	{
		return FALSE;
	}
	memcpy(vertexData, chunk.vertices.data(), numVertices * sizeof(Vector3));
	Renderer::Unlock_Vertex_Buffer_Range(chunk.vertexBuffer, vertexData, 0, numVertices);

	void *indexData = Renderer::Lock_Index_Buffer_Range(chunk.indexBuffer, 0, numIndices, D3DLOCK_DISCARD);
	if (indexData == nullptr)
	{
		return FALSE;
	}
	memcpy(indexData, chunk.indices.data(), numIndices * sizeof(UnsignedShort));
	Renderer::Unlock_Index_Buffer_Range(chunk.indexBuffer, indexData, 0, numIndices);
	return TRUE;
}

void drawChunk(const Chunk &chunk)
{
	const unsigned numVertices = static_cast<unsigned>(chunk.vertices.size());
	const unsigned numPolygons = static_cast<unsigned>(chunk.indices.size() / 3);
	const Matrix3D identity(true);
	Renderer::Set_Transform_Raw(RenderTransform_World, identity);
	Renderer::Set_Shadow_Volume_Stream(chunk.vertexBuffer);
	Renderer::Set_Shadow_Volume_Buffers(chunk.vertexBuffer, chunk.indexBuffer, 0);

	if (Renderer::Is_Triangle_Draw_Enabled())
	{
		Debug_Statistics::Record_DX8_Polys_And_Vertices(numPolygons, numVertices, ShaderClass::_PresetOpaqueShader);
		Renderer::Set_Shadow_Volume_Shader_Active(true);
		Renderer::Draw_Triangles_Raw(0, numPolygons, 0, numVertices);
		Renderer::Set_Shadow_Volume_Shader_Active(false);
	}
	Renderer::Unbind_Shadow_Buffers();
}

}

namespace GenOnlineShadowVolumeBatch
{

Bool isEnabled()
{
	static const char *value = getenv("GENONLINE_SHADOW_VOLUME_BATCH");
	static const Bool enabled = value != nullptr && value[0] != '\0' && value[0] != '0';
	return enabled;
}

void beginFrame()
{
	s_activeChunks = 0;
	s_state = isEnabled() ? BatchState_Collecting : BatchState_Idle;
}

Bool submitVolume(const Vector3 *vertices, Int numVertices, const UnsignedShort *indices, Int numPolygons,
	const Matrix3D &objectToWorld)
{
	if (s_state == BatchState_Idle)
	{
		return FALSE;
	}
	if (s_state == BatchState_Replaying)
	{
		return TRUE;
	}

	const Int numIndices = numPolygons * 3;
	// Both passes skip a volume this large, so the stencil counts stay balanced.
	if (numVertices > kChunkVertices || numIndices > kChunkIndices)
	{
		static Bool s_loggedOversizedVolume = FALSE;
		if (!s_loggedOversizedVolume)
		{
			s_loggedOversizedVolume = TRUE;
			DEBUG_LOG(("GenOnlineShadowVolumeBatch: skipping a shadow volume with %d vertices and %d indices", numVertices, numIndices));
		}
		return TRUE;
	}

	if (s_activeChunks == 0
		|| static_cast<Int>(s_chunks[s_activeChunks - 1].vertices.size()) + numVertices > kChunkVertices
		|| static_cast<Int>(s_chunks[s_activeChunks - 1].indices.size()) + numIndices > kChunkIndices)
	{
		if (s_activeChunks == s_chunks.size())
		{
			s_chunks.push_back(Chunk());
			s_chunks.back().vertices.reserve(kChunkVertices);
			s_chunks.back().indices.reserve(kChunkIndices);
		}
		Chunk &fresh = s_chunks[s_activeChunks];
		fresh.vertices.clear();
		fresh.indices.clear();
		fresh.uploaded = false;
		++s_activeChunks;
	}

	Chunk &chunk = s_chunks[s_activeChunks - 1];
	const Int baseVertex = static_cast<Int>(chunk.vertices.size());
	for (Int i = 0; i < numVertices; ++i)
	{
		Vector3 world;
		Matrix3D::Transform_Vector(objectToWorld, vertices[i], &world);
		chunk.vertices.push_back(world);
	}
	for (Int i = 0; i < numIndices; ++i)
	{
		chunk.indices.push_back(static_cast<UnsignedShort>(baseVertex + indices[i]));
	}
	return TRUE;
}

Bool drawPass()
{
	if (s_state == BatchState_Idle)
	{
		return FALSE;
	}
	if (s_state == BatchState_Collecting)
	{
		for (size_t i = 0; i < s_activeChunks; ++i)
		{
			s_chunks[i].uploaded = uploadChunk(s_chunks[i]);
		}
		s_state = BatchState_Replaying;
	}
	for (size_t i = 0; i < s_activeChunks; ++i)
	{
		if (s_chunks[i].uploaded)
		{
			drawChunk(s_chunks[i]);
		}
	}
	return s_activeChunks != 0;
}

void endFrame()
{
	s_state = BatchState_Idle;
}

void releaseResources()
{
	for (size_t i = 0; i < s_chunks.size(); ++i)
	{
		releaseChunkBuffers(s_chunks[i]);
	}
}

}

#include "GenOnlineSortedBatch.h"

#include "dx8fvf.h"
#include "shader.h"
#include "WWMath/matrix4.h"

#include <cmath>
#include <cstdlib>
#include <vector>

namespace
{

// The margin in normalized device coordinates covers several pixels, so the vertex transform of the GPU cannot make two separated triangles meet.
const float kScreenMargin = 0.01f;
const float kMinClipW = 1.0e-4f;
const unsigned kBatchWindow = 32;
const unsigned kMaxStateClasses = 256;

struct NodeInfo
{
	unsigned stateClass;
	bool additive;
};

struct ProjectedVertex
{
	float x;
	float y;
	bool valid;
};

struct Rect
{
	float minX;
	float minY;
	float maxX;
	float maxY;
};

struct TriangleInfo
{
	Rect rect;
	unsigned stateClass;
	bool bounded;
	bool additive;
};

struct Batch
{
	Rect rect;
	unsigned stateClass;
	bool bounded;
	bool additive;
	unsigned head;
	unsigned tail;
};

const unsigned kEndOfList = ~0u;

Matrix4x4 s_projection(true);
std::vector<NodeInfo> s_nodes;
std::vector<ProjectedVertex> s_vertices;
std::vector<TriangleInfo> s_triangles;
std::vector<unsigned> s_next;
std::vector<Batch> s_batches;
std::vector<unsigned> s_order;

// Additive blending without depth writes adds to the frame buffer, so these triangles give the same sum in any order.
bool Is_Additive(const ShaderClass &shader)
{
	if (shader.Get_Depth_Mask() != ShaderClass::DEPTH_WRITE_DISABLE || shader.Get_Dst_Blend_Func() != ShaderClass::DSTBLEND_ONE)
	{
		return false;
	}
	const ShaderClass::SrcBlendFuncType src = shader.Get_Src_Blend_Func();
	return src == ShaderClass::SRCBLEND_ONE || src == ShaderClass::SRCBLEND_SRC_ALPHA;
}

void Grow(Rect &rect, const Rect &other)
{
	if (other.minX < rect.minX)
	{
		rect.minX = other.minX;
	}
	if (other.minY < rect.minY)
	{
		rect.minY = other.minY;
	}
	if (other.maxX > rect.maxX)
	{
		rect.maxX = other.maxX;
	}
	if (other.maxY > rect.maxY)
	{
		rect.maxY = other.maxY;
	}
}

bool Overlaps(const Rect &a, const Rect &b)
{
	return a.minX <= b.maxX && b.minX <= a.maxX && a.minY <= b.maxY && b.minY <= a.maxY;
}

bool Conflicts(const TriangleInfo &triangle, const Batch &batch)
{
	if (triangle.additive && batch.additive)
	{
		return false;
	}
	if (!triangle.bounded || !batch.bounded)
	{
		return true;
	}
	return Overlaps(triangle.rect, batch.rect);
}

}

namespace GenOnlineSortedBatch
{

bool Is_Enabled()
{
	static const char *value = getenv("GENONLINE_PARTICLE_BATCH");
	static const bool enabled = value != nullptr && value[0] != '\0' && value[0] != '0';
	return enabled;
}

void Begin(const Matrix4x4 &projection, unsigned nodeCount, unsigned vertexCount)
{
	s_projection = projection;
	s_nodes.assign(nodeCount, NodeInfo());
	s_vertices.resize(vertexCount);
	s_triangles.clear();
}

void Add_Node(unsigned node, const VertexFormatXYZNDUV2 *vertices, unsigned vertexCount, unsigned firstVertex,
	const Matrix4x4 &viewWorld, const ShaderClass &shader, bool screenBox, bool additiveAllowed)
{
	s_nodes[node].additive = additiveAllowed && Is_Additive(shader);
	if (!screenBox)
	{
		for (unsigned v = 0; v < vertexCount; ++v)
		{
			s_vertices[firstVertex + v].valid = false;
		}
		return;
	}
	const Matrix4x4 m = s_projection * viewWorld;
	for (unsigned v = 0; v < vertexCount; ++v)
	{
		const VertexFormatXYZNDUV2 &src = vertices[v];
		ProjectedVertex &dst = s_vertices[firstVertex + v];
		const float w = m[3][0] * src.x + m[3][1] * src.y + m[3][2] * src.z + m[3][3];
		dst.valid = false;
		if (w > kMinClipW)
		{
			dst.x = (m[0][0] * src.x + m[0][1] * src.y + m[0][2] * src.z + m[0][3]) / w;
			dst.y = (m[1][0] * src.x + m[1][1] * src.y + m[1][2] * src.z + m[1][3]) / w;
			dst.valid = std::isfinite(dst.x) && std::isfinite(dst.y);
		}
	}
}

void Classify_Nodes(SameStateFunc sameState)
{
	static std::vector<unsigned> representatives;
	representatives.clear();
	for (unsigned node = 0; node < s_nodes.size(); ++node)
	{
		unsigned stateClass = kEndOfList;
		for (unsigned c = 0; c < representatives.size(); ++c)
		{
			if (sameState(representatives[c], node))
			{
				stateClass = c;
				break;
			}
		}
		if (stateClass == kEndOfList)
		{
			// A node outside every class only loses merges, because classes are a grouping hint and the draw loop still compares states.
			stateClass = static_cast<unsigned>(representatives.size()) + node;
			if (representatives.size() < kMaxStateClasses)
			{
				stateClass = static_cast<unsigned>(representatives.size());
				representatives.push_back(node);
			}
		}
		s_nodes[node].stateClass = stateClass;
	}
}

void Add_Triangle(unsigned short i, unsigned short j, unsigned short k, unsigned short node)
{
	TriangleInfo triangle;
	const NodeInfo &info = s_nodes[node];
	triangle.stateClass = info.stateClass;
	triangle.additive = info.additive;
	const ProjectedVertex &a = s_vertices[i];
	const ProjectedVertex &b = s_vertices[j];
	const ProjectedVertex &c = s_vertices[k];
	triangle.bounded = a.valid && b.valid && c.valid;
	if (triangle.bounded)
	{
		triangle.rect.minX = std::fmin(a.x, std::fmin(b.x, c.x)) - kScreenMargin;
		triangle.rect.minY = std::fmin(a.y, std::fmin(b.y, c.y)) - kScreenMargin;
		triangle.rect.maxX = std::fmax(a.x, std::fmax(b.x, c.x)) + kScreenMargin;
		triangle.rect.maxY = std::fmax(a.y, std::fmax(b.y, c.y)) + kScreenMargin;
	}
	else
	{
		triangle.rect.minX = triangle.rect.minY = triangle.rect.maxX = triangle.rect.maxY = 0.0f;
	}
	s_triangles.push_back(triangle);
}

const unsigned *Build_Order()
{
	const unsigned count = static_cast<unsigned>(s_triangles.size());
	s_next.assign(count, kEndOfList);
	s_order.resize(count);
	s_batches.clear();

	// A triangle joins the latest batch of its class that no batch drawn after it conflicts with, so every conflicting pair keeps its depth order.
	for (unsigned t = 0; t < count; ++t)
	{
		const TriangleInfo &triangle = s_triangles[t];
		const unsigned batchCount = static_cast<unsigned>(s_batches.size());
		const unsigned oldest = batchCount > kBatchWindow ? batchCount - kBatchWindow : 0;
		unsigned target = kEndOfList;
		for (unsigned b = batchCount; b > oldest; --b)
		{
			const Batch &batch = s_batches[b - 1];
			if (batch.stateClass == triangle.stateClass)
			{
				target = b - 1;
				break;
			}
			if (Conflicts(triangle, batch))
			{
				break;
			}
		}

		if (target == kEndOfList)
		{
			Batch batch;
			batch.rect = triangle.rect;
			batch.stateClass = triangle.stateClass;
			batch.bounded = triangle.bounded;
			batch.additive = triangle.additive;
			batch.head = t;
			batch.tail = t;
			s_batches.push_back(batch);
			continue;
		}

		Batch &batch = s_batches[target];
		if (batch.bounded && triangle.bounded)
		{
			Grow(batch.rect, triangle.rect);
		}
		batch.bounded = batch.bounded && triangle.bounded;
		batch.additive = batch.additive && triangle.additive;
		s_next[batch.tail] = t;
		batch.tail = t;
	}

	unsigned position = 0;
	for (size_t b = 0; b < s_batches.size(); ++b)
	{
		for (unsigned t = s_batches[b].head; t != kEndOfList; t = s_next[t])
		{
			s_order[position++] = t;
		}
	}

	s_triangles.clear();
	return s_order.empty() ? nullptr : &s_order[0];
}

}

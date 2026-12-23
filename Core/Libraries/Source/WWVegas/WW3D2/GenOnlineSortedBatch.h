#pragma once

class Matrix4x4;
class ShaderClass;
struct VertexFormatXYZNDUV2;

// Reorders the depth sorted triangles of the sorting pool into fewer draws.
// A triangle moves ahead of an earlier triangle only when the two cannot touch the same pixel or both blend additively without depth writes.
namespace GenOnlineSortedBatch
{

// GENONLINE_PARTICLE_BATCH is read once so the sorting pool takes one path for the whole session.
bool Is_Enabled();

typedef bool (*SameStateFunc)(unsigned nodeA, unsigned nodeB);

void Begin(const Matrix4x4 &projection, unsigned nodeCount, unsigned vertexCount);

// Vertex 0 of the node has the pool vertex index firstVertex.
// Without screenBox the node conflicts with every triangle that is not additive, and without additiveAllowed it is never additive.
void Add_Node(unsigned node, const VertexFormatXYZNDUV2 *vertices, unsigned vertexCount, unsigned firstVertex,
	const Matrix4x4 &viewWorld, const ShaderClass &shader, bool screenBox, bool additiveAllowed);

// Groups the nodes into render state classes with sameState, which compares two nodes the way the draw loop does.
void Classify_Nodes(SameStateFunc sameState);

void Add_Triangle(unsigned short i, unsigned short j, unsigned short k, unsigned short node);

// Returns, for each output position, the position of the added triangle to draw there, and clears the triangles.
const unsigned *Build_Order();

}

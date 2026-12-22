#pragma once

#include "Lib/BaseType.h"

class Matrix3D;
class Vector3;

// Stencil operations within one shadow volume pass commute, so merging the volumes of a pass into few draws keeps every stencil count.
namespace GenOnlineShadowVolumeBatch
{

// GENONLINE_SHADOW_VOLUME_BATCH is read once because it decides how shadow volumes store their geometry.
Bool isEnabled();

void beginFrame();

// Returns false when batching is inactive, true when the batch has the volume and the caller must not draw it.
Bool submitVolume(const Vector3 *vertices, Int numVertices, const UnsignedShort *indices, Int numPolygons,
	const Matrix3D &objectToWorld);

// Returns true when it replaced the stream source, index buffer and world transform.
Bool drawPass();

void endFrame();

void releaseResources();

}

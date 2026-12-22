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

///////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "Common/GenOnlineStaticDetailLevel.h"

// The presets name only the x86 CPUs of their time. A CPU without CPUID, such as arm64, stands in as the lowest of them
// and gets Low on any hardware, so the level follows the video chip by the rule of W3DShaderManager::getGPUPerformanceIndex.
namespace GenOnlineStaticDetailLevel
{
StaticGameLODLevel Recommend(StaticGameLODLevel, ChipsetType videoChipType)
{
	if (videoChipType >= DC_GENERIC_PIXEL_SHADER_1_1)
		return STATIC_GAME_LOD_VERY_HIGH;	//these chips draw the terrain in a single pass

	return STATIC_GAME_LOD_LOW;
}
}

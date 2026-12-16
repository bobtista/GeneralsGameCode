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

#include "GameNetwork/GenOnline/Provider/GenOnlinePluginKeys.h"

#include "GenOnlinePluginKeysConfig.h"

// The slots follow the rules of GenOnlinePluginKeys.h and hold the keys that the build pipeline passes in
// GENONLINE_PLUGIN_PUBLIC_KEY_CURRENT and GENONLINE_PLUGIN_PUBLIC_KEY_NEXT, so a pipeline that signs its own
// plugins builds a client that trusts them without a key in the repository.
namespace
{
constexpr const char* kPublicKeys[] = { GENONLINE_PLUGIN_PUBLIC_KEY_CURRENT, GENONLINE_PLUGIN_PUBLIC_KEY_NEXT };
} // namespace

std::span<const char* const> GenOnlinePluginKeys::GetPublicKeys()
{
	return kPublicKeys;
}

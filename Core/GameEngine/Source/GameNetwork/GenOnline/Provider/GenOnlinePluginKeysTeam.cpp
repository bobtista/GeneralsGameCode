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

// The slots follow the rules of GenOnlinePluginKeys.h and hold the keys of the Generals Online team.
namespace
{
// Key id: 3715FA3A98849F81
constexpr const char* kPluginsCurrent = "RWSBn4SYOvoVN/7IyKeITXnFjqN1CJ8wCBmQdNaG34qEh9Tk4gj+ieJF";

// Key id: E1CDD5B1BBA7B9F7
constexpr const char* kPluginsNext = "RWT3uae7sdXN4X2w/Eb+CjWDVK5kxTsf2movvJj5tX/yVAUi1MkgDTOw";

constexpr const char* kPublicKeys[] = { kPluginsCurrent, kPluginsNext };
} // namespace

std::span<const char* const> GenOnlinePluginKeys::GetPublicKeys()
{
	return kPublicKeys;
}

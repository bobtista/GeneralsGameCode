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

#include "GameNetwork/GenOnline/Provider/GenOnlinePluginDlopenSystem.h"

#include <fcntl.h>
#include <sys/param.h>
#include <unistd.h>

namespace GenOnlinePluginDlopenSystem
{
const char* ModuleSuffix()
{
	return ".dylib";
}

bool GetDescriptorPath(int descriptor, std::string& outPath)
{
	char path[MAXPATHLEN] = {};
	if (fcntl(descriptor, F_GETPATH, path) == -1)
	{
		return false;
	}

	outPath = path;
	return true;
}

bool HasCaseSensitiveNames(int folderDescriptor)
{
	return fpathconf(folderDescriptor, _PC_CASE_SENSITIVE) == 1;
}

// The manifest keys fold only ASCII letters, and a folder that is not case sensitive cannot hold two names that
// differ only in the case of other letters.
std::string FoldName(const std::string& name)
{
	std::string folded = name;
	for (char& c : folded)
	{
		if (c >= 'a' && c <= 'z')
		{
			c = static_cast<char>(c - 'a' + 'A');
		}
	}
	return folded;
}
} // namespace GenOnlinePluginDlopenSystem

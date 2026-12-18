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

#include "PreRTS.h"

#include "GameNetwork/GenOnline/GenOnlineReleaseBuild.h"

#include "Common/file.h"
#include "Common/FileSystem.h"
#include "Common/GlobalData.h"
#include "Common/version.h"
#include "GameNetwork/GenOnline/GenOnlineDefines.h"
#include "GameNetwork/GenOnline/GenOnlineInclude.h"
#include "GameNetwork/GenOnline/GenOnlineInit.h"
#include "GameNetwork/GenOnline/HTTP/HTTPManager.h"
#include "GameNetwork/GenOnline/json.hpp"

#include <map>
#include <vector>

#if !defined(_WIN32)
// Adds bytes the way CRC::computeCRC does.
static uint32_t AddToCRC(uint32_t crc, const void* bytes, size_t length)
{
	const uint8_t* byte = static_cast<const uint8_t*>(bytes);
	for (size_t i = 0; i < length; ++i)
	{
		crc = (crc << 1) + byte[i] + (crc >> 31);
	}
	return crc;
}

static bool s_bApplied = false;

static uint32_t AddFileToCRC(uint32_t crc, const char* path)
{
	File* file = TheFileSystem->openFile(path, File::READ | File::BINARY);
	if (file == nullptr)
	{
		return crc;
	}
	std::vector<uint8_t> block(65536);
	Int read = 0;
	while ((read = file->read(block.data(), static_cast<Int>(block.size()))) > 0)
	{
		crc = AddToCRC(crc, block.data(), static_cast<size_t>(read));
	}
	file->close();
	return crc;
}

// The service sends the checksum of the executable bytes alone, and GlobalData::generateExeCRC adds the rest in this order.
static uint32_t ReleaseExeCRC(uint32_t executableCRC)
{
	uint32_t crc = executableCRC;
	if (TheVersion != nullptr)
	{
		const UnsignedInt version = TheVersion->getVersionNumber();
		crc = AddToCRC(crc, &version, sizeof(version));
	}
	crc = AddFileToCRC(crc, "Data\\Scripts\\SkirmishScripts.scb");
	crc = AddFileToCRC(crc, "Data\\Scripts\\MultiplayerScripts.scb");
	return crc;
}
#endif

void GenOnlineReleaseBuild::ApplyOnce(const std::string& origin, std::function<void()> next)
{
#if defined(_WIN32)
	next();
#else
	GenOnlineServicesManager* pManager = GenOnlineServicesManager::GetInstance();
	if (s_bApplied || origin.empty() || pManager == nullptr || pManager->GetHTTPManager() == nullptr)
	{
		next();
		return;
	}
	const std::string url = origin + "/api/v1/release_build?client=" GENONLINE_CLIENT_ID;
	std::map<std::string, std::string> headers;
	pManager->GetHTTPManager()->SendGETRequest(url.c_str(), EIPProtocolVersion::DONT_CARE, headers,
		[next](bool bSuccess, int statusCode, std::string strBody, HTTPRequest*)
		{
			if (!s_bApplied && bSuccess && statusCode == 200)
			{
				try
				{
					const uint32_t executableCRC = nlohmann::json::parse(strBody).at("crc").get<uint32_t>();
					const uint32_t ownCRC = TheGlobalData->m_exeCRC;
					TheWritableGlobalData->m_exeCRC = ReleaseExeCRC(executableCRC);
					s_bApplied = true;
					NetworkLog(ELogVerbosity::LOG_RELEASE, "[AUTH]: Using the exe CRC %08X of the Windows release instead of %08X", TheGlobalData->m_exeCRC, ownCRC);
				}
				catch (const std::exception&)
				{
					NetworkLog(ELogVerbosity::LOG_RELEASE, "[AUTH]: Malformed release build response");
				}
			}
			else if (!s_bApplied)
			{
				NetworkLog(ELogVerbosity::LOG_RELEASE, "[AUTH]: The service named no release build (status %d), keeping the exe CRC %08X", statusCode, TheGlobalData->m_exeCRC);
			}
			next();
		}, nullptr, 10000);
#endif
}

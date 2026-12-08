/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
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

////////////////////////////////////////////////////////////////////////////////
//																																						//
//  (c) 2001-2003 Electronic Arts Inc.																				//
//																																						//
////////////////////////////////////////////////////////////////////////////////

// FILE: GameStateMap.cpp /////////////////////////////////////////////////////////////////////////
// Author: Colin Day, October 2002
// Desc:   Chunk in the save game file that will hold a pristine version of the map file
///////////////////////////////////////////////////////////////////////////////////////////////////

// INCLUDES ///////////////////////////////////////////////////////////////////////////////////////
#include "PreRTS.h"

#include "Common/file.h"
#include "GameClient/ClientInstance.h"
#include "Common/FileSystem.h"
#include "Common/GameState.h"
#include "Common/GameStateMap.h"
#include "Common/GlobalData.h"
#include "Common/Xfer.h"
#include "GameClient/CampaignManager.h"
#include "GameClient/GameClient.h"
#include "GameClient/MapUtil.h"
#include "GameLogic/GameLogic.h"
#include "GameNetwork/GameInfo.h"
#include "Common/Recorder.h"

// GLOBALS ////////////////////////////////////////////////////////////////////////////////////////
GameStateMap *TheGameStateMap = nullptr;


// METHODS ////////////////////////////////////////////////////////////////////////////////////////

// ------------------------------------------------------------------------------------------------
// ------------------------------------------------------------------------------------------------
GameStateMap::GameStateMap()
{

}

// ------------------------------------------------------------------------------------------------
// ------------------------------------------------------------------------------------------------
GameStateMap::~GameStateMap()
{

	//
	// clear the save directory of any temporary "scratch pad" maps that were extracted
	// from any previously loaded save game files
	//
	clearScratchPadMaps();

}

// ------------------------------------------------------------------------------------------------
/** Concurrent client instances share the save directory, so each one extracts the embedded map to
	* its own "<name>_i<id>.map" scratch file, the name clearScratchPadMaps treats as ours */
// ------------------------------------------------------------------------------------------------
static AsciiString instanceScratchMapName( const AsciiString& path )
{
	AsciiString base = path;
	if( base.endsWithNoCase( ".map" ) )
		base.truncateBy( 4 );

	// drop a suffix from an earlier instance so names don't grow on every save and load
	const char *s = base.reverseFind( '_' );
	if( s != nullptr && s[1] == 'i' && s[2] != 0 )
	{
		const char *d = s + 2;
		while( *d >= '0' && *d <= '9' )
			++d;
		if( *d == 0 )
			base.truncateBy( (Int)strlen( s ) );
	}

	AsciiString out;
	out.format( "%s_i%u.map", base.str(), rts::ClientInstance::getInstanceId() );
	return out;
}

// ------------------------------------------------------------------------------------------------
/** Embed the pristine map into the xfer stream */
// ------------------------------------------------------------------------------------------------
static void embedPristineMap( AsciiString map, Xfer *xfer )
{

	// open the map file
	File *file = TheFileSystem->openFile( map.str(), File::READ | File::BINARY );
	if( file == nullptr )
	{

		DEBUG_CRASH(( "embedPristineMap - Error opening source file '%s'", map.str() ));
		throw SC_INVALID_DATA;

	}

	// how big is the map file
	Int fileSize = file->seek( 0, File::END );

	// rewind to beginning of file
	file->seek( 0, File::START );

	// allocate buffer big enough to hold the entire map file
	char *buffer = new char[ fileSize ];
	if( buffer == nullptr )
	{

		DEBUG_CRASH(( "embedPristineMap - Unable to allocate buffer for file '%s'", map.str() ));
		throw SC_INVALID_DATA;

	}

	// copy the file to the buffer
	if( file->read( buffer, fileSize ) != fileSize )
	{

		delete[] buffer;

		DEBUG_CRASH(( "embedPristineMap - Error reading from file '%s'", map.str() ));
		throw SC_INVALID_DATA;

	}

	// close the BIG file
	file->close();

	// write the contents to the save file
	DEBUG_ASSERTCRASH( xfer->getXferMode() == XFER_SAVE, ("embedPristineMap - Unsupported xfer mode") );
	xfer->beginBlock();
	xfer->xferUser( buffer, fileSize );
	xfer->endBlock();

	// delete the buffer
	delete [] buffer;

}

// ------------------------------------------------------------------------------------------------
/** Embed an "in use" map into the xfer stream.  An "in use" map is one that has already
	* been pulled out of a save game file and parked in a temporary file in the save directory */
// ------------------------------------------------------------------------------------------------
static void embedInUseMap( AsciiString map, Xfer *xfer )
{
	FILE *fp = fopen( map.str(), "rb" );

	// sanity
	if( fp == nullptr )
	{

		DEBUG_CRASH(( "embedInUseMap - Unable to open file '%s'", map.str() ));
		throw SC_INVALID_DATA;

	}

	// how big is the file
	fseek( fp, 0, SEEK_END );
	Int fileSize = ftell( fp );

	// rewind file back to start
	fseek( fp, 0, SEEK_SET );

	// allocate a buffer big enough for the entire file
	char *buffer = new char[ fileSize ];
	if( buffer == nullptr )
	{

		DEBUG_CRASH(( "embedInUseMap - Unable to allocate buffer for file '%s'", map.str() ));
		throw SC_INVALID_DATA;

	}

	// read the entire file
	if( fread( buffer, 1, fileSize, fp ) != fileSize )
	{

		delete[] buffer;

		DEBUG_CRASH(( "embedInUseMap - Error reading from file '%s'", map.str() ));
		throw SC_INVALID_DATA;

	}

	// embed file into xfer stream
	xfer->beginBlock();
	xfer->xferUser( buffer, fileSize );
	xfer->endBlock();

	// close the file
	fclose( fp );

	// delete buffer
	delete [] buffer;

}

// ------------------------------------------------------------------------------------------------
/** Extract the map from the xfer stream and save as a file with filename 'mapToSave' */
// ------------------------------------------------------------------------------------------------
static void extractAndSaveMap( AsciiString mapToSave, Xfer *xfer )
{
	UnsignedInt dataSize;

	// open handle to output file
	FILE *fp = fopen( mapToSave.str(), "w+b" );
	if( fp == nullptr )
	{

		DEBUG_CRASH(( "extractAndSaveMap - Unable to open file '%s'", mapToSave.str() ));
		throw SC_INVALID_DATA;

	}

	// read data size from file
	dataSize = xfer->beginBlock();

	// allocate buffer big enough for the entire map file
	char *buffer = new char[ dataSize ];
	if( buffer == nullptr )
	{

		DEBUG_CRASH(( "extractAndSaveMap - Unable to allocate buffer for file '%s'", mapToSave.str() ));
		throw SC_INVALID_DATA;

	}

	// read map file
	xfer->xferUser( buffer, dataSize );

	// write contents of buffer to new file
	if( fwrite( buffer, 1, dataSize, fp ) != dataSize )
	{

		delete[] buffer;

		DEBUG_CRASH(( "extractAndSaveMap - Error writing to file '%s'", mapToSave.str() ));
		throw SC_INVALID_DATA;

	}

	// close the new file
	fclose( fp );

	// end of data block
	xfer->endBlock();

	// delete the buffer
	delete [] buffer;

}

// ------------------------------------------------------------------------------------------------
/** Xfer method
	* Version Info:
	* 1: Initial version
	* 2: Now storing the game mode from logic. Storing that here cause TheGameLogic->startNewGame
	*     needs to set up the player list based on it.
	*/
// ------------------------------------------------------------------------------------------------
// TheSuperHackers @feature bobtista 27/08/2026 Snapshot a live game info's slot layout into
// TheSkirmishGameInfo so a save carries the lobby state it was played with.
static void buildSnapshotFromGameInfo( GameInfo *sourceInfo )
{
	if( sourceInfo == nullptr || TheSkirmishGameInfo == nullptr )
	{
		return;
	}
	TheSkirmishGameInfo->enterGame();
	for( Int slotIndex = 0; slotIndex < MAX_SLOTS; ++slotIndex )
	{
		GameSlot *dst = TheSkirmishGameInfo->getSlot( slotIndex );
		const GameSlot *src = sourceInfo->getConstSlot( slotIndex );
		if( dst != nullptr && src != nullptr )
		{
			*dst = *src;
		}
	}
	// Slot IPs are not serialized, so a nonzero local IP can never match a restored slot;
	// zero resolves the first occupied player slot as local on load.
	TheSkirmishGameInfo->setLocalIP( 0 );
	TheSkirmishGameInfo->setCRCInterval( sourceInfo->getCRCInterval() );
	// TheSuperHackers @bugfix bobtista 29/08/2026 Carry the recorded map and seed too, or the
	// checkpoint's game info holds the nomap placeholder and cannot resume.
	TheSkirmishGameInfo->setMap( sourceInfo->getMap() );
	TheSkirmishGameInfo->setMapCRC( sourceInfo->getMapCRC() );
	TheSkirmishGameInfo->setMapSize( sourceInfo->getMapSize() );
	TheSkirmishGameInfo->setMapContentsMask( sourceInfo->getMapContentsMask() );
	TheSkirmishGameInfo->setSeed( sourceInfo->getSeed() );
	TheSkirmishGameInfo->startGame( sourceInfo->getGameID() );
}

// TheSuperHackers @bugfix bobtista 19/09/2026 A resumed playback never ran the game start that
// resolves the recorded slots, so its game info still holds unresolved sides. A snapshot built
// from it would load no players.
static Bool gameInfoSlotsResolved( const GameInfo *sourceInfo )
{
	if( sourceInfo == nullptr )
	{
		return FALSE;
	}
	for( Int slotIndex = 0; slotIndex < MAX_SLOTS; ++slotIndex )
	{
		const GameSlot *slot = sourceInfo->getConstSlot( slotIndex );
		if( slot != nullptr && slot->isOccupied() && slot->getPlayerTemplate() == PLAYERTEMPLATE_RANDOM )
		{
			return FALSE;
		}
	}
	return TRUE;
}

// ------------------------------------------------------------------------------------------------
void GameStateMap::xfer( Xfer *xfer )
{
	if( xfer->getXferMode() == XFER_LOAD )
	{
		TheGameLogic->setLoadingSave( TRUE );
	}

	// version
	const XferVersion currentVersion = 2;
	XferVersion version = currentVersion;
	xfer->xferVersion( &version, currentVersion );

	// get save game info
	SaveGameInfo *saveGameInfo = TheGameState->getSaveGameInfo();

	//
	// map filename, for purposes of saving we will always be saving a with a map filename
	// that refers to map in the save directory so we must always save a filename into
	// the file that is in the save directory
	//
	Bool firstSave = FALSE;  // TRUE if we haven't yet saved a pristine load of a new map
	if( xfer->getXferMode() == XFER_SAVE )
	{

		AsciiString mapLeafName = TheGameState->getMapLeafName(TheGlobalData->m_mapName);

		// construct filename to map in the save directory
		saveGameInfo->saveGameMapName = TheGameState->getFilePathInSaveDirectory(mapLeafName);

		// write map name. For cross-machine compatibility, we always write
		// it as just "Save\filename", not a full path.
		{
			AsciiString tmp = TheGameState->realMapPathToPortableMapPath(saveGameInfo->saveGameMapName);
			xfer->xferAsciiString( &tmp );
		}

		//
		// write pristine map name which is already in the member 'pristineMapName' from
		// a previous load, or in the instance where we are saving for the first time
		// and the global data map name refers to a pristine map we will copy it in there first
		//
		if (!TheGameState->isInSaveDirectory(TheGlobalData->m_mapName))
		{

			// copy the pristine name
			saveGameInfo->pristineMapName = TheGlobalData->m_mapName;

			//
			// this is also an indication that we are saving for the first time a brand new
			// map that has never been saved into this save file before (a save is also considered
			// to be a first save as long as we are writing data to disk without having loaded
			// this particular map from the save file ... so if you load USA01 for the first
			// time and save, that is a first save ... then, without quitting, if you save
			// again that is *also* considered a first save).  First save just determines
			// whether the map file we embed in the save file is taken from the maps directory
			// or from the temporary map extracted to the save directory from a load
			//
			firstSave = TRUE;

		}

		// save the pristine name
		// For cross-machine compatibility, we always write
		// it as just "Save\filename", not a full path.
		{
			AsciiString tmp = TheGameState->realMapPathToPortableMapPath(saveGameInfo->pristineMapName);
			xfer->xferAsciiString( &tmp );
		}

		if (currentVersion >= 2)
		{
			// TheSuperHackers @feature bobtista 24/08/2026 A save minted during replay playback is a checkpoint
			// of the recorded game, so record its game mode and it loads as a normal game, not a replay.
			Int gameMode = (Int)TheGameLogic->getGameMode();
			if( gameMode == GAME_REPLAY && TheRecorder != nullptr && TheRecorder->isPlaybackMode() )
			{
				gameMode = TheRecorder->getGameMode();

				// TheSuperHackers @feature bobtista 26/08/2026 A checkpoint of a multiplayer replay must load
				// without live network objects, so write it as a skirmish-shaped save.
				if( gameMode == GAME_LAN || gameMode == GAME_INTERNET ||
						TheRecorder->isMultiplayer() )
				{
					gameMode = GAME_SKIRMISH;
				}
			}
			xfer->xferInt( &gameMode);
		}

	}
	else
	{

		// read the save game map name
		AsciiString tmp;
		xfer->xferAsciiString( &tmp );

		saveGameInfo->saveGameMapName = TheGameState->portableMapPathToRealMapPath(tmp);

		if (!TheGameState->isInSaveDirectory(saveGameInfo->saveGameMapName))
		{
			DEBUG_CRASH(("GameState::xfer - The map filename read from the file '%s' is not in the SAVE directory, but should be",
												 saveGameInfo->saveGameMapName.str()) );
			throw SC_INVALID_DATA;
		}
		saveGameInfo->saveGameMapName = instanceScratchMapName( saveGameInfo->saveGameMapName );

		// set this map as the map to load in the global data
		TheWritableGlobalData->m_mapName = saveGameInfo->saveGameMapName;

		// read the pristine map filename
		xfer->xferAsciiString( &saveGameInfo->pristineMapName );
		saveGameInfo->pristineMapName = TheGameState->portableMapPathToRealMapPath(saveGameInfo->pristineMapName);

		if (currentVersion >= 2)
		{
			// get the game mode.
			Int gameMode;
			xfer->xferInt(&gameMode);
			TheGameLogic->setGameMode((GameMode)gameMode);
		}

	}

	// map data
	if( xfer->getXferMode() == XFER_SAVE )
	{

		//
		// if this is a first save from a pristine map load, we need to copy the pristine
		// map into the save game file
		//
		if( firstSave == TRUE )
		{

			embedPristineMap( saveGameInfo->pristineMapName, xfer );

		}
		else
		{

			//
			// this is *NOT* a first save from a pristine map, just read the map file
			// that was extracted from the save game file during the last load and embedd
			// that into the save game file
			//
			embedInUseMap( saveGameInfo->saveGameMapName, xfer );

		}

	}
	else
	{

		//
		// take the embedded map file out of the save file, and save as its own .map file
		// in the save directory temporarily
		//
		extractAndSaveMap( saveGameInfo->saveGameMapName, xfer );

	}

	//
	// it's important that early in the load process, we xfer the object ID counter
	// in the game logic ... this is necessary because there are flows of code that
	// create objects during the load of a save game that is *NOT FROM THE OBJECT BLOCK* of
	// code, such as loading bridges (which creates the bridge and tower objects).  We
	// are fancy and "do the right thing" in those situations, but we don't want to run
	// the risk of these objects being created and having overlapping IDs of anything
	// that we will load from the save file
	//
	ObjectID highObjectID = TheGameLogic->getObjectIDCounter();
	xfer->xferObjectID( &highObjectID );
	TheGameLogic->setObjectIDCounter( highObjectID );

	//
	// it is also equally important to xfer the drawable id counter early in the load process
	// because the act of creating objects also creates drawables, so when it comes time
	// to load the block of drawables we want to make sure that newly created drawables
	// at that time will never overlap IDs with any drawable created as part of an object
	// which then had its ID transferred in from the save file
	//
	DrawableID highDrawableID = TheGameClient->getDrawableIDCounter();
	xfer->xferDrawableID( &highDrawableID );
	TheGameClient->setDrawableIDCounter( highDrawableID );

	// Save the Game Info so the game can be started with the correct players on load
	Int effectiveGameMode = TheGameLogic->getGameMode();
	if( effectiveGameMode == GAME_REPLAY && TheRecorder != nullptr && TheRecorder->isPlaybackMode() )
	{
		// A checkpoint of a replayed game carries the recorded game's info (see the game mode
		// note above). Multiplayer replays checkpoint as skirmish-shaped saves.
		effectiveGameMode = TheRecorder->getGameMode();
		// TheSuperHackers @bugfix bobtista 05/09/2026 A multiplayer session recorded as a single player game
		// still built its sides the skirmish way, so its checkpoint must be written as skirmish too.
		if( effectiveGameMode == GAME_LAN || effectiveGameMode == GAME_INTERNET ||
				TheRecorder->isMultiplayer() )
		{
			effectiveGameMode = GAME_SKIRMISH;
		}
	}
	// TheSuperHackers @feature bobtista 27/08/2026 A synchronized multiplayer save carries its slot layout,
	// so every LAN-mode save embeds the lobby snapshot and any reader, networked or not, must consume it.
	if( effectiveGameMode == GAME_LAN &&
			(TheNetwork != nullptr || xfer->getXferMode() == XFER_LOAD) )
	{
		effectiveGameMode = GAME_SKIRMISH;
		if( xfer->getXferMode() == XFER_LOAD && TheNetwork == nullptr )
		{
			// A multiplayer save loaded without a network continues offline: the rest of the
			// start pipeline has no LAN-without-network path, and replay checkpoints already
			// take the skirmish shape for the same reason.
			TheGameLogic->setGameMode( GAME_SKIRMISH );
		}
	}
	if( effectiveGameMode == GAME_SKIRMISH )
	{
		// TheSuperHackers @bugfix bobtista 11/09/2026 A snapshot this loader created is rebuilt from the
		// live game on every save, so a later checkpoint never carries a stale lobby.
		static Bool s_ownSnapshot = FALSE;
		if( TheSkirmishGameInfo==nullptr )
		{
			TheSkirmishGameInfo = NEW SkirmishGameInfo;
			TheSkirmishGameInfo->init();
			TheSkirmishGameInfo->clearSlotList();
			TheSkirmishGameInfo->reset();
			s_ownSnapshot = TRUE;
		}
		if( s_ownSnapshot && xfer->getXferMode() == XFER_SAVE )
		{
			if( TheRecorder != nullptr && TheRecorder->isPlaybackMode() )
			{
				if( gameInfoSlotsResolved( TheRecorder->getGameInfo() ) )
				{
					buildSnapshotFromGameInfo( TheRecorder->getGameInfo() );
				}
			}
			else if( TheNetwork != nullptr && TheGameInfo != nullptr )
			{
				if( gameInfoSlotsResolved( TheGameInfo ) )
				{
					buildSnapshotFromGameInfo( TheGameInfo );
				}
			}
		}
		xfer->xferSnapshot(TheSkirmishGameInfo);
		// TheSuperHackers @bugfix bobtista 28/08/2026 The snapshot carries no local identity, so side
		// construction made the first occupied slot local. Stamp the resuming slot before sides are built.
		if( xfer->getXferMode() == XFER_LOAD && TheGlobalData->m_resumeAsSlot >= 0 &&
				TheSkirmishGameInfo != nullptr )
		{
			GameSlot *resumeSlot = TheSkirmishGameInfo->getSlot( TheGlobalData->m_resumeAsSlot );
			if( resumeSlot != nullptr && resumeSlot->isHuman() )
			{
				UnsignedInt localKey = 1 + (UnsignedInt)TheGlobalData->m_resumeAsSlot;
				resumeSlot->setIP( localKey );
				TheSkirmishGameInfo->setLocalIP( localKey );
			}
		}
	}
	else
	{
		delete TheSkirmishGameInfo;
		TheSkirmishGameInfo = nullptr;
	}

	//
	// for loading, start a new game (flagged from a save game) ... this will load the map and all the
	// things in the map file that don't don't change (terrain, triggers, teams, script
	// definitions) etc
	//
	if( xfer->getXferMode() == XFER_LOAD )
	{
		TheGameLogic->startNewGame( TRUE );
		TheGameLogic->setLoadingSave( FALSE );
	}

}

// ------------------------------------------------------------------------------------------------
/** Delete any scratch pad maps in the save directory.  Scratch pad maps are maps that
	* were embedded in previously loaded save game files and temporarily written out as
	* their own file so that those map files could be loaded as a part of the load game
	* process */
// ------------------------------------------------------------------------------------------------
void GameStateMap::clearScratchPadMaps()
{

	// remember the current directory
	char currentDirectory[ _MAX_PATH ];
	GetCurrentDirectory( _MAX_PATH, currentDirectory );

	// switch into the save directory
	SetCurrentDirectory( TheGameState->getSaveDirectory().str() );

	// iterate all items in the directory
	AsciiString fileToDelete;
	WIN32_FIND_DATA item;  // search item
	HANDLE hFile = INVALID_HANDLE_VALUE;  // handle for search resources
	Bool done = FALSE;
	Bool first = TRUE;
	while( done == FALSE )
	{

		// first, clear flag for deleting file
		fileToDelete.clear();

		// if our first time through we need to start the search
		if( first )
		{

			// start search
			hFile = FindFirstFile( "*", &item );
			if( hFile == INVALID_HANDLE_VALUE )
				return;

			// we are no longer on our first item
			first = FALSE;

		}

		// see if this is a file, and therefore a possible .map file
		if( !(item.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) )
		{

			// see if there is a ".map" at end of this filename
			Char *c = strrchr( item.cFileName, '.' );
			if( c && stricmp( c, ".map" ) == 0 )
			{
				// TheSuperHackers @bugfix bobtista 27/08/2026 Concurrent client instances share this directory,
				// so only delete our own instance's scratch maps and legacy unsuffixed ones.
				AsciiString ggcOwn;
				ggcOwn.format("_i%u.map", rts::ClientInstance::getInstanceId());
				const Int nameLen = strlen( item.cFileName );
				const Int ownLen = ggcOwn.getLength();
				const Bool ownFile = nameLen >= ownLen && ggcOwn.compareNoCase( item.cFileName + nameLen - ownLen ) == 0;
				const char *ggcSuffix = strrchr( item.cFileName, '_' );
				const Bool peerFile = ggcSuffix != nullptr && ggcSuffix[1] == 'i' && ggcSuffix[2] >= '0' && ggcSuffix[2] <= '9';
				if( ownFile || peerFile == FALSE )
				{
					fileToDelete.set( item.cFileName );  // we want to delete this one
				}
			}

		}

		//
		// find the next file before we delete this one, this is probably not necessary
		// to structure things this way so that the find next occurs before the file
		// delete, but it seems more correct to do so
		//
		if( FindNextFile( hFile, &item ) == 0 )
			done = TRUE;

		// delete file if set
		if( fileToDelete.isEmpty() == FALSE )
			DeleteFile( fileToDelete.str() );

	}

	// close search resources
	FindClose( hFile );

	// restore our directory to the current directory
	SetCurrentDirectory( currentDirectory );

}

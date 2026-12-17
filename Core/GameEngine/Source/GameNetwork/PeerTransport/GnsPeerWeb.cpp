// A browser cannot send UDP, so on the web the GameNetworkingSockets library never initializes and no peer connects.

#include "GameNetwork/PeerTransport/GnsPeerNetwork.h"
#include "GameNetwork/PeerTransport/GnsPeerTransport.h"

#include <steam/isteamnetworkingsockets.h>
#include <steam/isteamnetworkingutils.h>

class GnsSignalingClient
{
};

bool GnsPeerLibrary::s_bInitialized = false;

bool GnsPeerLibrary::EnsureInitialized(int64_t userID, const GnsNetworkConfig& config, IGnsPeerListener* pListener)
{
	(void)userID;
	(void)config;
	(void)pListener;
	PeerTransportLog(PeerLogLevel::Release, "NetworkMeshLibrary::EnsureInitialized: the web build has no GameNetworkingSockets");
	return false;
}

void GnsPeerLibrary::Shutdown()
{
}

void GnsPeerLibrary::Tick()
{
}

GnsPeerNetwork::GnsPeerNetwork()
{
}

GnsPeerNetwork::~GnsPeerNetwork()
{
}

bool GnsPeerNetwork::Init(const GnsNetworkConfig& config, IPeerSignalChannel* pChannel)
{
	(void)pChannel;
	m_config = config;
	return false;
}

bool GnsPeerNetwork::CreateListenSocket()
{
	return false;
}

void GnsPeerNetwork::SetTurnCredentials(const std::string& strUsername, const std::string& strToken)
{
	(void)strUsername;
	(void)strToken;
}

HSteamNetConnection GnsPeerNetwork::Connect(int64_t remoteUserID, int virtualPortRemote, bool bRelay, bool bRetryTimeouts)
{
	(void)remoteUserID;
	(void)virtualPortRemote;
	(void)bRelay;
	(void)bRetryTimeouts;
	return k_HSteamNetConnection_Invalid;
}

void GnsPeerNetwork::ApplyIncomingSetup(HSteamNetConnection hConnection, int64_t userID, const GnsIncomingSetup& setup)
{
	(void)hConnection;
	(void)userID;
	(void)setup;
}

void GnsPeerNetwork::HoldIncoming(int64_t userID, HSteamNetConnection hConnection)
{
	(void)userID;
	(void)hConnection;
}

void GnsPeerNetwork::ForgetHeldIncoming(HSteamNetConnection hConnection)
{
	(void)hConnection;
}

HSteamNetConnection GnsPeerNetwork::TakeHeldIncoming(int64_t userID)
{
	(void)userID;
	return k_HSteamNetConnection_Invalid;
}

void GnsPeerNetwork::AcceptHeldIncoming(HSteamNetConnection hConnection, int64_t userID, const GnsIncomingSetup& setup)
{
	(void)hConnection;
	(void)userID;
	(void)setup;
}

void GnsPeerNetwork::Poll()
{
}

void GnsPeerNetwork::CloseListenSocket()
{
}

void GnsPeerNetwork::CloseConnection(HSteamNetConnection hConnection, int reason, const char* szDebug)
{
	(void)hConnection;
	(void)reason;
	(void)szDebug;
}

GnsPeerTransport::GnsPeerTransport(int64_t userID, HSteamNetConnection hConnection)
	: m_userID(userID)
	, m_hConnection(hConnection)
{
}

void GnsPeerTransport::NameConnection(HSteamNetConnection hConnection, int64_t userID)
{
	(void)hConnection;
	(void)userID;
}

std::string GnsPeerTransport::GetLabel() const
{
	return "GNS";
}

bool GnsPeerTransport::CanSend() const
{
	return false;
}

void GnsPeerTransport::Close(const char* szReason)
{
	(void)szReason;
}

void GnsPeerTransport::Forget()
{
	m_hConnection = k_HSteamNetConnection_Invalid;
}

int GnsPeerTransport::SendFramed(const uint8_t* data, size_t len, int sendFlags)
{
	(void)data;
	(void)len;
	(void)sendFlags;
	return k_peerSendNoConnection;
}

void GnsPeerTransport::Flush()
{
}

int GnsPeerTransport::GetPendingReliableBytes() const
{
	return -1;
}

int GnsPeerTransport::Receive(int maxFrames, const PeerFrameHandler& handler)
{
	(void)maxFrames;
	(void)handler;
	return 0;
}

int GnsPeerTransport::GetLatency() const
{
	return -1;
}

PeerRoute GnsPeerTransport::GetRoute(bool bPeerConnected) const
{
	(void)bPeerConnected;
	return PeerRoute::Disconnected;
}

bool GnsPeerTransport::IsIPv4() const
{
	return false;
}

bool GnsPeerTransport::GetDetailedStats(std::string& text) const
{
	(void)text;
	return false;
}

int64_t GnsPeerTransport::GetArrivalMs(const SteamNetworkingMessage_t* msg)
{
	(void)msg;
	return 0;
}

// The connection list of the local API reads the remote address only for a valid connection, which never exists here.
ISteamNetworkingSockets* SteamNetworkingSockets_LibV12()
{
	return nullptr;
}

void SteamNetworkingIPAddr_ToString(const SteamNetworkingIPAddr* pAddr, char* buf, size_t cbBuf, bool bWithPort)
{
	(void)pAddr;
	(void)bWithPort;
	if (buf != nullptr && cbBuf > 0)
	{
		buf[0] = '\0';
	}
}

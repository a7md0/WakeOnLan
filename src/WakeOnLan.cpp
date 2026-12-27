#include "WakeOnLan.h"

WakeOnLan::WakeOnLan(const WiFiUDP& _udpSock) {
	(void)_udpSock;
}

void WakeOnLan::setBroadcastAddress(IPAddress _broadcastAddress) {
	broadcastAddress = _broadcastAddress;
}

void WakeOnLan::setRepeat(uint8_t _repeatPacket, unsigned long _delayPacket) {
	repeatPacket = _repeatPacket;
	delayPacket = _delayPacket;
}

IPAddress WakeOnLan::calculateBroadcastAddress(IPAddress _ipAddress, IPAddress _subnetMask) {
	for (int i = 0; i < 4; i++)
		broadcastAddress[i] = ~_subnetMask[i] | _ipAddress[i];

	return broadcastAddress;
}

bool WakeOnLan::stringToArray(uint8_t* _macAddress, const char* _macString) {
	if (_macAddress == nullptr || _macString == nullptr)
		return false;

	char macFormat[23 + 1];
	unsigned int tempMACAddress[6];

	if (strlen(_macString) == 12)  // FFFFFFFFFFFF
		sprintf(macFormat, "%%2x%%2x%%2x%%2x%%2x%%2x");
	else if (strlen(_macString) == 14)  // FFFF-FFFF-FFFF
		sprintf(macFormat, "%%2x%%2x%c%%2x%%2x%c%%2x%%2x", _macString[4], _macString[9]);
	else if (strlen(_macString) == 17)  // FF-FF-FF-FF-FF-FF
		sprintf(macFormat, "%%2x%c%%2x%c%%2x%c%%2x%c%%2x%c%%2x", _macString[2], _macString[5], _macString[8], _macString[11], _macString[14]);
	else
		return false;

	int j = sscanf(_macString, (const char*)macFormat, &tempMACAddress[0], &tempMACAddress[1], &tempMACAddress[2], &tempMACAddress[3], &tempMACAddress[4], &tempMACAddress[5]);
	if (j == 6) {
		for (uint8_t i = 0; i < sizeof(tempMACAddress) / sizeof(*tempMACAddress); i++)
			_macAddress[i] = (uint8_t)tempMACAddress[i];

		return true;
	}

	return false;
}

bool WakeOnLan::sendMagicPacket(String _macString, uint16_t _portNum) {
	return sendMagicPacket(_macString.c_str(), _portNum);
}

bool WakeOnLan::sendSecureMagicPacket(String _macString, String _secureOn, uint16_t _portNum) {
	return sendSecureMagicPacket(_macString.c_str(), _secureOn.c_str(), _portNum);
}

bool WakeOnLan::sendMagicPacket(const char* _macAddress, uint16_t _portNum) {
	uint8_t macAddress[6];

	bool res = stringToArray(macAddress, _macAddress);
	if (!res)
		return false;

	return sendMagicPacket(macAddress, sizeof(macAddress), _portNum);
}

bool WakeOnLan::sendSecureMagicPacket(const char* _macAddress, const char* _secureOn, uint16_t _portNum) {
	uint8_t macAddress[6];
	uint8_t secureOn[6];

	bool res = stringToArray(macAddress, _macAddress);
	if (!res)
		return false;

	bool res2 = stringToArray(secureOn, _secureOn);
	if (!res2)
		return false;

	return sendSecureMagicPacket(macAddress, sizeof(macAddress), secureOn, sizeof(secureOn), _portNum);
}

bool WakeOnLan::sendMagicPacket(uint8_t* pMacAddress, size_t sizeOfMacAddress, uint16_t portNum) {
	uint8_t packet[MAGIC_PACKET_SIZE];
	uint8_t* magicPacket = packet;
	size_t magicPacketSize = sizeof(packet);

	if (!generateMagicPacket(magicPacket, magicPacketSize, pMacAddress, sizeOfMacAddress))
		return false;

	return sendPacket(packet, sizeof(packet), portNum);
}

bool WakeOnLan::sendSecureMagicPacket(uint8_t* pMacAddress, size_t sizeOfMacAddress, uint8_t* pSecureOn, size_t sizeOfSecureOn, uint16_t portNum) {
	uint8_t packet[SECURE_MAGIC_PACKET_SIZE];
	uint8_t* magicPacket = packet;
	size_t magicPacketSize = sizeof(packet);

	if (!generateSecureMagicPacket(magicPacket, magicPacketSize, pMacAddress, sizeOfMacAddress, pSecureOn, sizeOfSecureOn))
		return false;

	return sendPacket(packet, sizeof(packet), portNum);
}

bool WakeOnLan::sendPacket(const uint8_t* packet, size_t packetSize, uint16_t portNum) {
	int successNum = 0;

	for (uint8_t i = 0; i < repeatPacket; i++) {
		if (udpSock.beginPacket(broadcastAddress, portNum)) {
			size_t written = udpSock.write(packet, packetSize);

			// Always end the packet, so a partial write is not left in the buffer
			if (udpSock.endPacket() && written == packetSize)
				successNum++;
		}

		if (delayPacket > 0)
			delay(delayPacket);
	}

	return successNum == repeatPacket;
}

bool WakeOnLan::generateMagicPacket(uint8_t*& pMagicPacket, size_t& sizeOfMagicPacket, uint8_t* pMacAddress, size_t sizeOfMacAddress) {
	if (pMagicPacket == nullptr || sizeOfMagicPacket < MAGIC_PACKET_SIZE)
		return false;

	if (pMacAddress == nullptr || sizeOfMacAddress != MAC_SIZE)
		return false;

	memset(pMagicPacket, 0xFF, SYNC_SIZE);

	for (size_t i = 0; i < 16; i++)
		memcpy(&pMagicPacket[SYNC_SIZE + (i * MAC_SIZE)], pMacAddress, MAC_SIZE);

	return true;
}

bool WakeOnLan::generateSecureMagicPacket(uint8_t*& pMagicPacket, size_t& sizeOfMagicPacket, uint8_t* pMacAddress, size_t sizeOfMacAddress, uint8_t* pSecureOn, size_t sizeOfSecureOn) {
	if (sizeOfMagicPacket < SECURE_MAGIC_PACKET_SIZE)
		return false;

	if (pSecureOn == nullptr || sizeOfSecureOn != MAC_SIZE)
		return false;

	if (!generateMagicPacket(pMagicPacket, sizeOfMagicPacket, pMacAddress, sizeOfMacAddress))
		return false;

	memcpy(&pMagicPacket[MAGIC_PACKET_SIZE], pSecureOn, MAC_SIZE);

	return true;
}

#ifndef WakeOnLan_h
#define WakeOnLan_h

#include <WiFiUdp.h>
#include <Arduino.h>

class WakeOnLan {
   private:
	static const size_t MAC_SIZE = 6;
	static const size_t SYNC_SIZE = 6;
	static const size_t MAGIC_PACKET_SIZE = SYNC_SIZE + (MAC_SIZE * 16);  // FF*6 + MAC*16
	static const size_t SECURE_MAGIC_PACKET_SIZE = MAGIC_PACKET_SIZE + MAC_SIZE;  // FF*6 + MAC*16 + SecureOn

	WiFiUDP udpSock;
	IPAddress broadcastAddress = IPAddress(255, 255, 255, 255);

	uint8_t repeatPacket = 1;
	unsigned long delayPacket = 0;

	bool sendPacket(const uint8_t* packet, size_t packetSize, uint16_t portNum);

   public:
	// The argument is kept for source compatibility only, the library uses its own socket.
	// Copying a WiFiUDP which is already in use is unsafe on ESP32 (both copies free the same buffer and socket).
	WakeOnLan(const WiFiUDP& _udpSock);

	WakeOnLan(const WakeOnLan&) = delete;
	WakeOnLan& operator=(const WakeOnLan&) = delete;

	void setBroadcastAddress(IPAddress _broadcastAddress);
	void setRepeat(uint8_t _repeatPacket, unsigned long _delayPacket);
	
	IPAddress calculateBroadcastAddress(IPAddress _ipAddress, IPAddress _subnetMask);
	
	bool stringToArray(uint8_t* _macAddress, const char* _macString);

	bool sendMagicPacket(String _macString, uint16_t _portNum = 9);
	bool sendSecureMagicPacket(String _macString, String _secureOn, uint16_t _portNum = 9);

	bool sendMagicPacket(const char* _macAddress, uint16_t _portNum = 9);
	bool sendSecureMagicPacket(const char* _macAddress, const char* _secureOn, uint16_t _portNum = 9);

	bool sendMagicPacket(uint8_t* pMacAddress, size_t sizeOfMacAddress, uint16_t portNum = 9);
	bool sendSecureMagicPacket(uint8_t* pMacAddress, size_t sizeOfMacAddress, uint8_t* pSecureOn, size_t sizeOfSecureOn, uint16_t portNum = 9);

	// Return false without writing anything if a MAC/SecureOn size is not 6 or the output buffer is too small (102 bytes, 108 with SecureOn).
	bool generateMagicPacket(uint8_t*& pMagicPacket, size_t& sizeOfMagicPacket, uint8_t* pMacAddress, size_t sizeOfMacAddress);
	bool generateSecureMagicPacket(uint8_t*& pMagicPacket, size_t& sizeOfMagicPacket, uint8_t* pMacAddress, size_t sizeOfMacAddress, uint8_t* pSecureOn, size_t sizeOfSecureOn);
};

#endif

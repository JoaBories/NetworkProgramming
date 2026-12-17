#include <SDL.h>
#include <SDL_net.h>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

#include "Net.h"
#include "Utils.h"

//======================================
//  _____ ___________ _   _ ___________ 
// /  ___|  ___| ___ \ | | |  ___| ___ \
// \ `--.| |__ | |_/ / | | | |__ | |_/ /
//  `--. \  __||    /| | | |  __||    / 
// /\__/ / |___| |\ \\ \_/ / |___| |\ \ 
// \____/\____/\_| \_|\___/\____/\_| \_|
//======================================

struct messageLog
{
	std::string message;
	std::string pseudo;
};

struct userInfo
{
	TCPsocket clientSocket;
	std::string skinName;
};

IPaddress serverIp;
TCPsocket serverSocket;
uint16_t usingPort = 4242;
SDLNet_SocketSet socketSet;

std::vector<messageLog> Log;
std::unordered_map<std::string, userInfo> Users;

void sendAll(const std::string& message);
void disconnect(const TCPsocket& clientSocket, const std::string& pseudo);

int main(int argc, char* argv[])
{
	std::cout << "Starting server...\n";
	std::cout << "Enter port:";
	
	{
		std::string portInput;
		std::cin >> portInput;
		
		uint16_t port = 0xFFFF;
		bool error = false;
		try { port = std::stoi(portInput); }
		catch (std::exception& e)
		{
			std::cerr << "Bad port parameter: " << e.what() << '\n';
			std::cout << "Will use default port.\n";
			error = true;
		}
		
		if (!error) usingPort = port;
	}
	
	std::cout << "Using port: " << usingPort << '\n';
	
	if (SDLNet_Init() == -1) {
		std::cerr << "SDLNet_Init error: " << SDLNet_GetError() << '\n';
		return 1;
	}

	std::cout << "Kili Chat server init !\n";
	
	// Getting own ip
	if (SDLNet_ResolveHost(&serverIp, nullptr, usingPort) == -1)
	{
		std::cerr << "Resolve host error: " << SDLNet_GetError() << '\n';
		SDLNet_Quit();
		return 1;
	}
	
	// Opening socket
	serverSocket = SDLNet_TCP_Open(&serverIp);
	if (!serverSocket)
	{
		std::cerr << "TCP Open socket error: " << SDLNet_GetError() << '\n';
		SDLNet_Quit();
		return 1;
	}
	
	std::cout << "connect on local network using: \n";
	std::cout << SDLNet_ResolveIP(&serverIp) << ":" << std::to_string(usingPort) << '\n';
	
	socketSet = SDLNet_AllocSocketSet(8);
	
	while (true)
	{
		{ // newcomer acceptation
			const TCPsocket clientSocket = SDLNet_TCP_Accept(serverSocket);
			if (clientSocket) {
				std::cout << "A client reached the server!\n";
			
				std::string msg = Net::receiveFrom(clientSocket);
				std::vector<std::string> command = Utils::breakString(msg, ' ');
				if (command[0] == "/connect" && command.size() > 2)
				{
					if (!command[1].empty() && !Users.contains(command[1]))
					{
						const bool serverFull = SDLNet_TCP_AddSocket(socketSet, clientSocket) == -1;
						if (!serverFull)
						{
							Net::sendVerification(clientSocket, true);
							
							std::string bundle = command[1] + " " + command[2];
							for (const auto& [pseudo, user] : Users) bundle += " " + pseudo + " " + user.skinName;
							Net::sendTo(clientSocket, bundle);
							
							sendAll("/newcat " + command[1] + " " + command[2]);
							Users[command[1]] = { clientSocket, command[2] };
							std::cout << command[1] << " has joined !\n";
						}
						else
						{
							Net::sendVerification(clientSocket, false);
						}
					}
					else
					{
						Net::sendVerification(clientSocket, false);
					}
				}
			}
		}
		
		{ // client inputs
			if (SDLNet_CheckSockets(socketSet, 1)!=0 && !Users.empty())
			{
				for (const auto& [pseudo, user] : Users)
				{
					if (SDLNet_SocketReady(user.clientSocket))
					{
						std::string msg = Net::receiveFrom(user.clientSocket);
						if (msg.empty()) break;
						
						if (msg[0] == '/')
						{
							std::vector<std::string> command = Utils::breakString(msg, ' ');
							
							if (command[0] == "/disconnect")
							{
								std::cout << pseudo << " disconnected" << '\n';
								Net::sendVerification(user.clientSocket, true);
								disconnect(user.clientSocket, pseudo);
							}
							else if (command[0] == "/tap")
							{
								sendAll("/tap " + pseudo);
							}
							else if (command[0] == "/skin" && command.size() > 1)
							{
								std::cout << pseudo << " switched skin to: " << command[1] << '\n';
								Net::sendVerification(user.clientSocket, true);
								if (Users.contains(pseudo)) Users[pseudo].skinName = command[1];
								sendAll("/newcat " + pseudo + " " + command[1]);
							}
						}
						else
						{
							std::cout << pseudo << " -: " << msg << '\n';
							Net::sendVerification(user.clientSocket, true);
							sendAll(pseudo + ": " + msg);
						}
						
						break;
					}
				}
			}
		}
	}
	
	SDLNet_FreeSocketSet(socketSet);
}

void sendAll(const std::string& message)
{
	for (const auto& [pseudo, user] : Users)
	{
		Net::sendTo(user.clientSocket, message);
	}
}

void disconnect(const TCPsocket& clientSocket, const std::string& pseudo)
{
	sendAll("/disconnected " + pseudo);
	Users.erase(pseudo);
	SDLNet_TCP_DelSocket(socketSet, clientSocket);
}
